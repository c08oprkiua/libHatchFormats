# libHatchFormats

## NOTE: This library is WIP and may be subject to memory leaks and other bugs.
 
This is a small, minimal-dependency C library that handles the serialization and deserializaiton of various specialized formats of the [Hatch Game Engine](https://github.com/HatchGameEngine/HatchGameEngine). 

# Goals
* Simple to integrate into other projects (only relies on C stdlib, and zlib for certain features/formats).
* APIs for loading, saving, and manipulating file data.
* Relatively small, easy-to-follow code.

# Non-Goals
* Absolute performance, particularly for loading/saving. This library is mostly for more easily making tooling, not for runtime purposes. It uses a lot of function pointers internally to simplify the amount of code that needs to be written, which is not good for performance due to indirection.
* Providing use frameworks for these files, such as a VM for running HSL bytecode or a scene processing engine for HSCN scenes.

There are various demos of the library in the `demos/` directory. These will be compiled with the library if `-DCOMPILE_DEMOS` is passed in when invoking CMake. These are also public domain/Unlicense licensed, like the library.

# Roadmap/features

### Archive (`.hatch`)
- [x] Basic reading
  - [x] Decryption
  - [ ] Decompression (requires zlib)
- [x] Basic writing
  - [ ] Encryption
  - [ ] Compression (requires zlib)

### HSL Bytecode (`.ibc`)
- [x] Basic reading 
- [ ] Basic writing

### HSL Object Index (`Objects.hcm`)
- [ ] Basic reading 
- [ ] Basic writing

### Hatch Scene (`.hscn`)
- [ ] Basic reading (requires zlib)
- [ ] Basic writing (requires zlib)

### Hatch Animation (`.bin`)
- [ ] Basic reading
- [ ] Basic writing

### Hatch Model (`.hmdl`)
- [ ] Basic reading
- [ ] Basic writing
