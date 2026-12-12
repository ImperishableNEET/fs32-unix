# Research Unix V6 on Field Station 32

Research Unix Sixth Edition boots from an RK05 disk through a software PDP-11 running on the Field Station 32 guest CPU.

![fsfetch drawing the Field Station 32 in the Unix shell](screenshots/fsfetch.png)

![EVERYBIT running the Cellular Automaton cartridge in Unix V6](screenshots/everybit.png)

## EVERYBIT: THE KILLER APP

Some operating systems ship with a calculator. Some ship with a card game. Ours ships with an entire second console.

EVERYBIT is the most ambitious program ever bundled with a disk operating system: a complete, cycle-accurate\* emulation of the [Absolute 64](https://github.com/ImperishableNEET/absolute-64), the 1996 tabletop console that won the bit wars by having exactly 64 bits of memory and admitting it.

- All 64 bits. Emulated. Every one of them.
- Octabyte Surge Processing, faithfully reproduced inside a PDP-11 or an IBM PC, inside a console that was never sold.
- Runs at speeds its designers never imagined. Some of them slower.
- No ninth byte. We checked.

Type `everybit`, or `a64` if you're in a hurry. You are not in a hurry. You are running this on a Field Station 32.

Every OS needs its Minesweeper. Ours needed a whole other computer.

\* The Absolute 64 has no instruction cycles, only an 8 Hz clock, so this claim cannot be disproven.

In the Field Station 32 fiction, Torment Nexus, LLC developed the Unix and DOS editions of EVERYBIT as 1995 internal tool disks. Torment Nexus, LLC was a second-party developer for the N32, building its flagship, Theseus. When the N32 was cancelled, the studio was left with Field Station 32 dev kits and no console. It shipped the cheapest one it could imagine instead: the Absolute 64, holiday 1996, developed on those same dev kits with EVERYBIT. Torment Nexus engineers used EVERYBIT to write the Absolute 64 launch cartridges a year before the hardware shipped.

**Everybit** is the bundled terminal edition of Absolute 64’s Cellular Automaton cartridge. At the Unix prompt, type `everybit` and press Enter. In Everybit, press Enter for a Life generation or type `h` and press Enter for the [1996 campaign and machine guide](#what-is-the-absolute-64).

- [Download the standalone HTML player](https://github.com/ImperishableNEET/fs32-unix/releases/latest/download/FS32-Unix-V6.html) and open it in a desktop browser.
- [Download the cartridge](https://github.com/ImperishableNEET/fs32-unix/releases/latest/download/FS32-Unix-V6.fc32) and mount it in the stock Field Station 32 launcher.

The player opens at a restored Unix shell. Click inside the terminal, type `fsfetch` or `echo field | wc`, and press Enter. Commands can take several seconds at the stock instruction budget. Choose **Cold boot** to load the kernel from disk. Disk writes last for the session.

## Programs inside the cartridge

```sh
fsfetch
head -n 3 /etc/passwd
basename /usr/bin/strings
seq 2 2 8
strings /usr/bin/fsfetch
fortune
everybit
```

`fsfetch` draws the N32 development kit in ASCII and lists the guest, disk and station configuration. `head` reads a file or standard input. `seq` uses integer steps from −32767 to 32767. `strings` prints printable ASCII runs of four characters or more from a file or standard input. `fortune` uses the guest clock to pick an original field note.

The original disk also includes `ed`, `cc`, `as`, `ar`, `ld`, `bc`, `cal`, `grep`, `pr`, `tee`, and `wc`. The new commands are in `/usr/bin`. Their source is on the guest disk in `/usr/src`, with a copy of the license in `/usr/src/fs32mit`. You can also browse the [source](tools) and [MIT license](tools/LICENSE) here.

To rebuild an added command, run `chdir /tmp`, then `cc /usr/src/name.c`, and move the resulting `a.out` into `/usr/bin/name`. The historical compiler and C library are on the cartridge.

### What is the Absolute 64?

The Absolute 64 is a tabletop arcade machine that never existed. Its
fictional maker, Torment Nexus, LLC, took the 1990s bit wars literally: in
1996 it sold a 64-bit console with exactly 64 bits of writable memory in the
whole machine.

One 64-bit register is the RAM, the video memory and the save file. The
cartridge holds only read-only logic that computes the next eight bytes. The
display is an 8 x 8 grid of red LEDs, one bit per lamp, clocked at 8 Hz.

Launch cartridges: Tennis, Growing Snake, Block Drop, Brick Breaker and
Cellular Automaton. $199.99.

**From the Holiday 1996 campaign**

> "64 bits. All 64. All at once."
>
> "Octabyte Surge Processing moves the entire writable memory in one transfer."
>
> "Has everything. Except a ninth byte."
>
> "Scores as high as fifteen."
>
> "Every bit counts."

The [Cellular Automaton cartridge](https://github.com/ImperishableNEET/absolute-64) has a Unix edition built into this disk. Type `everybit` and press Enter. The shorter `a64` also works. Press Enter again for a Life generation, type `s` and press Enter for Sparks, or pick a pattern with `1` through `5`. Type `h` for help and `q` to leave. Enter submits a typed letter or number.

See [the source and license notices](NOTICE.md), [the PyPDP11 MIT license](reference/LICENSE), and [the Caldera license](reference/Caldera-license.pdf).

This product includes software developed or owned by Caldera International, Inc.
