/* SPDX-License-Identifier: MIT */
main(argc, argv)
char **argv;
{
    char *p;
    char buf[256];
    int fd, count, i, n, end;

    count = 10;
    fd = 0;
    if (argc > 1 && argv[1][0] == '-') {
        p = argv[1] + 1;
        if (*p == 'n' && p[1] == 0) {
            if (argc < 3)
                usage();
            --argc;
            ++argv;
            p = argv[1];
        }
        count = 0;
        if (*p == 0)
            usage();
        while (*p) {
            if (*p < '0' || *p > '9' || count > (32767 - (*p - '0')) / 10)
                usage();
            count = count * 10 + (*p++ - '0');
        }
        --argc;
        ++argv;
    }
    if (argc > 2)
        usage();
    if (argc == 2 && (fd = open(argv[1], 0)) < 0)
        fail("head: cannot open input\n");
    while (count > 0) {
        n = read(fd, buf, sizeof buf);
        if (n < 0)
            fail("head: read failed\n");
        if (n == 0)
            break;
        for (end = 0; end < n && count > 0; ++end)
            if (buf[end] == '\n')
                --count;
        for (i = 0; i < end; i = i + n) {
            n = write(1, buf + i, end - i);
            if (n <= 0)
                fail("head: write failed\n");
        }
    }
    if (fd != 0)
        close(fd);
    exit(0);
}

usage()
{
    fail("usage: head [-n lines | -lines] [file]\n");
}

fail(s)
char *s;
{
    char *end;

    for (end = s; *end; ++end)
        ;
    write(2, s, end - s);
    exit(1);
}
