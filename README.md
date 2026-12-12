# Research Unix V6 on Field Station 32

Research Unix Sixth Edition boots from an RK05 disk through a software PDP-11 running on the Field Station 32 guest CPU.

- [Download the standalone HTML player](https://github.com/ImperishableNEET/fs32-unix/releases/download/v0.1.0/FS32-Unix-V6.html) and open it in a desktop browser.
- [Download the cartridge](https://github.com/ImperishableNEET/fs32-unix/releases/download/v0.1.0/FS32-Unix-V6.fc32) and mount it in the stock Field Station 32 launcher.

The player opens at a restored Unix shell. Click inside the terminal, type `pwd` or `echo field | wc`, and press Enter. Commands can take several seconds at the stock instruction budget. Choose **Cold boot** to load the kernel from disk. Disk writes last for the session.

See [the source and license notices](NOTICE.md), [the PyPDP11 MIT license](reference/LICENSE), and [the Caldera license](reference/Caldera-license.pdf).

This product includes software developed or owned by Caldera International, Inc.
