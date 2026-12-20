# Bambu Machine

Bambu Terminal Machine is a virtual machine/console inspired by the NES, SNES, Genesis and one of the biggest inspirations, the VT100. This project involved research and development of new experimental structures, which may even look strange to other people. But, consider this as just a laboratory project.

Bambu Terminal was meant to implement an interrupt that would allow communication over the internet, simulating the operation of the VT100 terminal. But, the development was unfortunately paused. And also, a lot of what was the main goal has already been implemented and is ready to use.

From the beginning to the final stage of the project, it did not rely on the help of AI for code generation, research or the creative stage. Only translation and adjustments of this and other documentation were done using it.

## How to Build

Bambu Terminal uses my build tool Forge Build, and depends only on the SDL3 library and the Clang/GCC compiler.

With Forge Build installed, you only need to run:

```sh
forge build
```

After compiling the project, you will need the `bambu-build` tool to compile the virtual machine font and the simple text editor.

```sh
bambu-build font ./Sources/Firmware/vgarom.txt ./.forge/<release, preview or debug>/bambu-machine.fnt
bambu-build ./Sources/Firmware/editor.asm ./.forge/<release, preview or debug>/bambu-machine.bin
```

The Bambu Machine font is based on vgarom-8x14, from the FreeBSD 15.0 console fonts, in the PSFTX text representation distributed by The ZAP Group Australia. The file was modified to follow a simpler format to parse.

## License

This project is licensed under the **BSD 3-Clause License**. See the [license file](LICENSE.txt) in the root of the repository for more details.