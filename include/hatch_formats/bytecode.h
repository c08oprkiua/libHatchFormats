#ifndef LIBHATCHFMTS_BYTECODE_H
#define LIBHATCHFMTS_BYTECODE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef enum HSLOptions {
    HAS_DEBUG_INFO = 1 << 0,
	HAS_SOURCE_FILENAME = 1 << 1,
	HAS_BYTECODE_VARNAMES = 1 << 2,
	HAS_BREAKPOINTS = 1 << 3,

	FULL_DEBUG_OPTIONS = 0xFF
} HSLOptions;

typedef enum HSLOpCodes {
    OP_ERROR = 0,
	OP_CONSTANT,
	// Classes and Instances
	OP_DEFINE_GLOBAL,
	OP_GET_PROPERTY,
	OP_SET_PROPERTY,
	OP_GET_GLOBAL,
	OP_SET_GLOBAL,
	OP_GET_LOCAL,
	OP_SET_LOCAL,
	//
	OP_PRINT_STACK,
	//
	OP_INHERIT,
	OP_RETURN,
	OP_METHOD_V4,
	OP_CLASS,
	// Function Operations
	OP_CALL,
	OP_SUPER,
	OP_INVOKE_V3,
	// Jumping
	OP_JUMP,
	OP_JUMP_IF_FALSE,
	OP_JUMP_BACK,
	// Stack Operation
	OP_POP,
	OP_COPY,
	// Numeric Operations
	OP_ADD,
	OP_SUBTRACT,
	OP_MULTIPLY,
	OP_DIVIDE,
	OP_MODULO,
	OP_NEGATE,
	OP_INCREMENT,
	OP_DECREMENT,
	// Bit Operations
	OP_BITSHIFT_LEFT,
	OP_BITSHIFT_RIGHT,
	// Constants
	OP_NULL,
	OP_TRUE,
	OP_FALSE,
	// Bitwise Operations
	OP_BW_NOT,
	OP_BW_AND,
	OP_BW_OR,
	OP_BW_XOR,
	// Logical Operations
	OP_LG_NOT,
	OP_LG_AND,
	OP_LG_OR,
	// Equality and Comparison Operators
	OP_EQUAL,
	OP_EQUAL_NOT,
	OP_GREATER,
	OP_GREATER_EQUAL,
	OP_LESS,
	OP_LESS_EQUAL,
	//
	OP_PRINT,
	OP_ENUM_NEXT,
	OP_SAVE_VALUE,
	OP_LOAD_VALUE,
	OP_WITH,
	OP_GET_ELEMENT,
	OP_SET_ELEMENT,
	OP_NEW_ARRAY,
	OP_NEW_MAP,
	//
	OP_SWITCH_TABLE,
	OP_FAILSAFE,
	OP_EVENT_V4,
	OP_TYPEOF,
	OP_NEW,
	OP_IMPORT,
	OP_SWITCH,
	OP_POPN,
	OP_HAS_PROPERTY,
	OP_IMPORT_MODULE,
	OP_ADD_ENUM,
	OP_NEW_ENUM,
	OP_GET_SUPERCLASS,
	OP_GET_MODULE_LOCAL,
	OP_SET_MODULE_LOCAL,
	OP_DEFINE_MODULE_LOCAL,
	OP_USE_NAMESPACE,
	OP_DEFINE_CONSTANT,
	OP_INTEGER,
	OP_DECIMAL,
	OP_INVOKE,
	OP_SUPER_INVOKE,
	OP_EVENT,
	OP_METHOD,

	OP_LAST

} HSLOpCodes;

typedef struct HSLVariable {
    union {
        float f;
        int i;
        char *str;
    };
    uint8_t type;
} HSLVariable;

typedef struct HSLDebugVariable {
    HSLVariable core;
    char *name;
    // Pointer to a generic newline-seperated list of metadata for the type.
    // For example, for ints, this could contain metadata that suggests values should be restricted to an enum's bounds.
    //char *metadata;
    uint8_t flags;
} HSLDebugVariable;

typedef struct HSLFunction {
	//Obj object;
	int arg_count, min_arg_count; //AKA Arity, MinArity
	int up_value_count;
	uint32_t hash;
	uint32_t opcode_count, code_length, const_count;
	uint8_t *bytecode; //AKA Code
	int *lines; //AKA Chunk.Lines, prolly debug info
	HSLVariable *const_vars;

	const char *name;
} HSLFunction;

typedef struct HSLBytecode {
    char *source_file;

    uint32_t *function_hashes;
    HSLFunction *functions;

    uint32_t *token_hashes;
    const char **token_names;

    uint32_t function_count, token_count;

    uint8_t version, options;

} HSLBytecode;

// Open (and then initalize) the HSLBytecode object.
int HSLBytecode_open(HSLBytecode *p_this, const char *p_path);
// Initialize a HSLBytecode object based on file data loaded into RAM.
int HSLBytecode_load(HSLBytecode *p_this, uint8_t *p_data, size_t p_data_size);


HSLFunction *HSLBytecode_get_function(HSLBytecode *p_this, const uint32_t p_hash);

#ifdef __cplusplus
}
#endif

#endif
