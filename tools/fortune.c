/* SPDX-License-Identifier: MIT */
char *signs[] {
    "Measure across the stream before the crossing washes out.",
    "The blank spaces on the map are a good place to start.",
    "A survey mark is a promise to come back and check.",
    "The best way out may be a road the map has forgotten.",
    "If a disk answers on the second try, count the first.",
    "Some roads are easier to follow after the snow.",
    "Listen under the bridge before you look for the water.",
    "The machine can keep time. The weather won't."
};

main()
{
    int now[2];
    char *s, *end;

    time(now);
    s = signs[now[1] & 7];
    for (end = s; *end; ++end)
        ;
    if (write(1, s, end - s) != end - s || write(1, "\n", 1) != 1)
        exit(1);
    exit(0);
}
