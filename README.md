# libHatchFormats

## NOTE: This library is WIP and may be subject to memory leaks and other bugs.
 
This is a small, minimal-dependency C library that handles the serialization and deserializaiton of various specialized formats of the [Hatch Game Engine](). 

# Goals
* Simple to integrate into other projects (only relies on C stdlib and zlib)
* Only handles loading, saving, and basic data manipulation; does not include things like the HSL VM

There are various demos of the library in the `demos/` directory. These will be compiled with the library if `-DCOMPILE_DEMOS` is passed in when invoking CMake. These are also public domain/Unlicense licensed, like the library.

# Roadmap

### Archive (`.hatch`)

- [x] Basic reading
  - [x] Decryption
  - [ ] Decompression (requires zlib)

- [x] Basic writing
  - [ ] Encryption
  - [ ] Compression (requires zlib)

### HSL Bytecode (`.ibc`)
- [x] Basic reading
  - [ ] 
- [x] Basic writing