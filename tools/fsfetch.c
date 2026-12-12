/* SPDX-License-Identifier: MIT */
main()
{
    line("  .-------------------.   Field Station 32\n");
    line("  |  .-------------.  |   N32 development kit\n");
    line("  |  |   F S 3 2   |  |   OS    Research Unix Sixth Edition\n");
    line("  |  |   >_        |  |   CPU   PDP-11 in FieldCPU software\n");
    line("  |  '-------------'  |   Disk  RK05 boot volume\n");
    line("  | [==]         o o  |   Host  2 MiB FieldCPU RAM\n");
    line("  '-------------------'   Rate  100,000 guest dispatches / 60 Hz blank\n");
    exit(0);
}

line(s)
char *s;
{
    char *end;

    for (end = s; *end; ++end)
        ;
    if (write(1, s, end - s) != end - s)
        exit(1);
}
