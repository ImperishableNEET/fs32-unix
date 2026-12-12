/* SPDX-License-Identifier: MIT */
main(argc, argv)
char **argv;
{
    char *base, *end, *p, *suffix, *s;

    if (argc < 2 || argc > 3) {
        s = "usage: basename path [suffix]\n";
        write(2, s, 30);
        exit(1);
    }
    p = argv[1];
    for (end = p; *end; ++end)
        ;
    while (end > p + 1 && end[-1] == '/')
        --end;
    base = end;
    if (end == p + 1 && *p == '/')
        base = p;
    else
        while (base > p && base[-1] != '/')
            --base;
    if (argc == 3) {
        suffix = argv[2];
        for (s = suffix; *s; ++s)
            ;
        p = end;
        while (s > suffix && p > base && p[-1] == s[-1]) {
            --s;
            --p;
        }
        if (s == suffix && p > base)
            end = p;
    }
    if (write(1, base, end - base) != end - base || write(1, "\n", 1) != 1)
        exit(1);
    exit(0);
}
