# Research Unix V6 for Field Station 32

Research Unix Sixth Edition boots from an RK05 disk through a software PDP-11 running on the Field Station 32 guest CPU.

- [Download the standalone HTML player](https://github.com/ImperishableNEET/fs32-unix/releases/latest/download/FS32-Unix-V6.html) and open it in a desktop browser.
- [Download the cartridge](https://github.com/ImperishableNEET/fs32-unix/releases/latest/download/FS32-Unix-V6.fc32) and mount it in the stock Field Station 32 launcher.

At the restored shell, run `fsfetch` to see the station details or `everybit` to play.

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

### Playing Everybit

Run `everybit` or `a64` for the Cellular Automaton cartridge. Press Enter for one Life generation. Type `s` for Sparks, `1` through `5` for presets, `h` for the Holiday 1996 campaign and machine guide, or `q` to quit. Press Enter to submit a letter or number.

The player opens at a restored Unix shell. Click inside the terminal before typing. Commands can take several seconds at the stock instruction budget. Choose **Cold boot** to load the kernel from disk. Disk writes last for the session.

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

See [the source and license notices](NOTICE.md), [the PyPDP11 MIT license](reference/LICENSE), and [the Caldera license](reference/Caldera-license.pdf).

This product includes software developed or owned by Caldera International, Inc.
