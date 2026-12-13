# Source notices

The project uses the Field Station 32 machine from the adjacent project's github-release directory under its LICENSE-FS32. The generated portable emulator embeds its license and vendor notices. No hardware or scheduler file is modified.

The JavaScript PDP-11 reference is by Julius Schmidt (2011). The reference sources are from https://github.com/aiju/js-pdp11/tree/9bb327e719e0a2bcbbf8e67fa5543e411c18396f . The MIT attribution for the original and for Andriy Makukha's 2019 port appears in the latter's source header: https://github.com/amakukha/PyPDP11/blob/71794eccdfaab03d05c919599b7bc3f36a14b874/pdp11.py . The original JS files are unmodified. The native ROM incorporates an adapted integer-only translation of the original instruction interpreter.

The base RK05 disk is the 2,077,696-byte rk0.img distributed with Andriy Makukha's MIT-licensed PyPDP11 at https://github.com/amakukha/PyPDP11/blob/71794eccdfaab03d05c919599b7bc3f36a14b874/rk0.img . SHA-256 4467a1051fbf6bb361652134f9d06a713c66ffcabf23bbd3575e2d3fcf694f76. This is that project's working V6 disk, including its upstream additions, rather than a bit-identical original release tape.

The four commands supplied by PyPDP11 and their source files match the PyPDP11 `tools` directory at that revision. `touch` and `v7sum` are V7 backports covered by the Caldera license and the PyPDP11 MIT notice for the port work. `unhex` and the PyPDP11 portions of `base64` are MIT-licensed. The `base64` decoder cites the C example in Wikibooks. Revision 4488226 records the public-domain declaration for that example at https://en.wikibooks.org/wiki/Special:PermanentLink/4488226#C_2 . The declaration applies to the C example.

The Field Station 32 release adds seven programs in `/usr/bin`: `head`, `basename`, `seq`, `strings`, `fortune`, `fsfetch`, and `everybit`. The `a64` entry is a hard link to `everybit`. Their original C source, field notes, ASCII art, and Absolute 64 help text are under [tools/LICENSE](tools/LICENSE). Their C sources and license also ship on the guest disk under `/usr/src`. The programs were compiled and linked against the historical V6 C runtime by the guest compiler. The launcher's saved shell was rebuilt from a cold boot of the modified disk.

The historical Unix software is covered by Caldera International's release of ancient UNIX, including Sixth Edition and derived binaries. See the included Caldera-license.pdf (https://www.tuhs.org/Archive/Caldera-license.pdf). The old startup banner is part of the supplied disk. This product includes software developed or owned by Caldera International, Inc. Disk images and saved machine state retain these notices.

The production N32 C interpreter adapts the same js-pdp11 integer core by Julius Schmidt. It cold-boots the exact v0.1.1 distribution RK05 with the installed tools and source notices. RK05 SHA-256 `d93c291a8276f78447b90edd323dbea832b999064dc5afcb52ce418827409e7d`.
