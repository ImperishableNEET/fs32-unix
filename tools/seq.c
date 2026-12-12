/* SPDX-License-Identifier: MIT */
main(argc, argv)
char **argv;
{
    int first, step, last, n;

    if (argc < 2 || argc > 4)
        usage();
    first = 1;
    step = 1;
    if (argc > 2)
        first = number(argv[1]);
    if (argc == 4)
        step = number(argv[2]);
    last = number(argv[argc - 1]);
    if (step == 0)
        usage();
    for (n = first; step > 0 ? n <= last : n >= last; n = n + step) {
        printf("%d\n", n);
        if ((step > 0 && n > 32767 - step) || (step < 0 && n < -32767 - step))
            break;
    }
    exit(0);
}

number(p)
char *p;
{
    int neg, n, digit;

    neg = *p == '-';
    if (neg || *p == '+')
        ++p;
    n = 0;
    if (*p == 0)
        usage();
    while (*p) {
        digit = *p++ - '0';
        if (digit < 0 || digit > 9 || n > (32767 - digit) / 10)
            usage();
        n = n * 10 + digit;
    }
    return(neg ? -n : n);
}

usage()
{
    char *s;

    s = "usage: seq [first [step]] last (integers -32767 to 32767)\n";
    write(2, s, 58);
    exit(1);
}
