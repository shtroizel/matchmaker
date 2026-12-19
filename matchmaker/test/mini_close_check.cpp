// mini_close_check <libmatchmaker.so>
// Opens a matchmaker library, looks up and completes each of its terms, and closes it, four times. Each
// close must unload the library and every library of its folder, and give back what it allocated: the
// blocks malloc hands out and takes back are counted by wrapping malloc, calloc, realloc and free in this
// program, which every library calls. The C library keeps some blocks across a close and reuses them at
// the next open, so the count after the second close is the one the later closes must keep. The first
// call after each open, mm_count(), must allocate nothing. Needs glibc.
#include <dirent.h>
#include <dlfcn.h>

#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>



extern "C" void * __libc_malloc(size_t);
extern "C" void * __libc_calloc(size_t, size_t);
extern "C" void * __libc_realloc(void *, size_t);
extern "C" void * __libc_memalign(size_t, size_t);
extern "C" void __libc_free(void *);

static long live = 0;
static long allocations = 0;


extern "C" void * malloc(size_t size)
{
    void * const p = __libc_malloc(size);
    if (nullptr != p)
    {
        ++live;
        ++allocations;
    }
    return p;
}


extern "C" void * calloc(size_t count, size_t size)
{
    void * const p = __libc_calloc(count, size);
    if (nullptr != p)
    {
        ++live;
        ++allocations;
    }
    return p;
}


extern "C" void * realloc(void * old, size_t size)
{
    void * const p = __libc_realloc(old, size);
    if (nullptr == old && nullptr != p)
        ++live;
    else if (nullptr != old && 0 == size)
        --live;
    if (0 != size)
        ++allocations;
    return p;
}


extern "C" void * memalign(size_t alignment, size_t size)
{
    void * const p = __libc_memalign(alignment, size);
    if (nullptr != p)
    {
        ++live;
        ++allocations;
    }
    return p;
}


extern "C" void * aligned_alloc(size_t alignment, size_t size) { return memalign(alignment, size); }


extern "C" int posix_memalign(void ** out, size_t alignment, size_t size)
{
    void * const p = memalign(alignment, size);
    if (nullptr == p)
        return 12;
    *out = p;
    return 0;
}


extern "C" void free(void * p)
{
    if (nullptr != p)
        --live;
    __libc_free(p);
}



namespace
{
    std::vector<std::string> libraries_of(std::string const & folder)
    {
        std::vector<std::string> libraries;
        DIR * const dir = opendir(folder.c_str());
        if (nullptr == dir)
            return libraries;
        for (dirent * entry = readdir(dir); nullptr != entry; entry = readdir(dir))
        {
            std::string const name = entry->d_name;
            if (name.size() > 3 && name.compare(name.size() - 3, 3, ".so") == 0)
                libraries.push_back(folder + "/" + name);
        }
        closedir(dir);
        return libraries;
    }


    template<typename F>
    F resolve(void * library, char const * name)
    {
        return reinterpret_cast<F>(dlsym(library, name));
    }


    bool counts_without_allocating(void * library)
    {
        auto const mm_count = resolve<int (*)()>(library, "mm_count");
        if (nullptr == mm_count)
        {
            std::printf("missing mm_count\n");
            return false;
        }
        long const before = allocations;
        mm_count();
        if (allocations != before)
        {
            std::printf("FAILED: mm_count() allocated %ld blocks\n", allocations - before);
            return false;
        }
        return true;
    }


    bool use(void * library)
    {
        auto const mm_count = resolve<int (*)()>(library, "mm_count");
        auto const mm_at = resolve<char const * (*)(int, int *)>(library, "mm_at");
        auto const mm_lookup = resolve<int (*)(char const *, bool *)>(library, "mm_lookup");
        auto const mm_complete = resolve<void (*)(char const *, int *, int *)>(library, "mm_complete");
        if (nullptr == mm_count || nullptr == mm_at || nullptr == mm_lookup || nullptr == mm_complete)
        {
            std::printf("missing mm_count, mm_at, mm_lookup or mm_complete\n");
            return false;
        }
        int found_all = 0;
        for (int i = 0; i < mm_count(); ++i)
        {
            std::string const term = mm_at(i, nullptr);
            bool found = false;
            if (mm_lookup(term.c_str(), &found) == i && found)
                ++found_all;
            int start = 0;
            int length = 0;
            mm_complete(term.c_str(), &start, &length);
        }
        if (found_all != mm_count())
        {
            std::printf("%d of %d terms look themselves up\n", found_all, mm_count());
            return false;
        }
        return mm_count() > 0;
    }
}



int main(int argc, char ** argv)
{
    if (argc != 2)
    {
        std::printf("usage: mini_close_check <libmatchmaker.so>\n");
        return 2;
    }
    std::string const path = argv[1];
    std::vector<std::string> const libraries = libraries_of(path.substr(0, path.rfind('/')));

    int const rounds = 4;
    std::vector<long> after_close;
    long const at_start = live;
    for (int round = 1; round <= rounds; ++round)
    {
        void * const library = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (nullptr == library)
        {
            std::printf("dlopen: %s\n", dlerror());
            return 2;
        }
        if (!counts_without_allocating(library) || !use(library))
            return 1;
        long const open = live - at_start;
        dlclose(library);
        after_close.push_back(live - at_start);
        std::printf("round %d: %ld blocks while open, %ld after the close\n", round, open,
                    after_close.back());

        for (auto const & l : libraries)
        {
            void * const still = dlopen(l.c_str(), RTLD_NOW | RTLD_LOCAL | RTLD_NOLOAD);
            if (nullptr != still)
            {
                dlclose(still);
                std::printf("FAILED: %s is still loaded after close %d\n", l.c_str(), round);
                return 1;
            }
        }
    }

    if (after_close.back() != after_close[1])
    {
        std::printf("FAILED: %ld blocks stay after close %d, %ld after close 2\n", after_close.back(),
                    rounds, after_close[1]);
        return 1;
    }
    std::printf("ok\n");
    return 0;
}
