# Bambu Assembly Language

This documentation will explain the operation and technical details of the Bambu Machine Assembly language. This document is extremely important for understanding the operation of assembler instructions and directives.

It is recommended that you also read [The first "Hello World" in Assembly](hello_world.md) to understand the structure of a project for the Bambu platform using Assembly language.

## Constant Values

* Integers

Integer values in Bambu Assembly are numbers ranging from 0 to 65535 (UINT16_MAX).

They can be written using hexadecimal (using the # prefix) or directly as decimal values (without a prefix).

Octal is not available for integers.

* Arrays

There are two types of arrays in Bambu Assembly, using assembler directives such as DB and DW, as well as byte generators such as DZ. You will see more about this in the next category.

* Strings

Like on other computers, Strings are a type of byte array, an array of characters.

Strings support various escapes, which are used to control the Terminal. The vast majority of escapes have been implemented, such as \a, \b, \e, \f, \n, \r, \t, and \v.

You can also add octal numbers to strings using the escape character \ followed by the octal number.

## Assembler Directives

Assembler directives are responsible for automating code generation or preparing structures that cannot be written during the execution. They are very important for drawing sprites, create sound melodies, audio samples, and more.

* DB

This directive is used to instruct the assembler to add 1 byte to the location where it was declared. Each byte must be separated by a comma, without omitting any. The comma should not be added to the last byte of the array.

This directive is used to implement strings, considering that strings are a type of byte array.

* DW

This directive is used to instruct the assembler to add a word to the file, which is equivalent to exactly 2 bytes. For example, all the numbers, including all the characters of a string, will be stored in a 2-byte integer.

This directive is focused on implementing audio samples, data buffers, or other things, considering that there is no RAM in the Bambu Machine. The ROM carries statically allocated regions to be used during the execution.

* DZ

This directive is used to instruct the assembler to generate an array of X bytes in the location where it was declared. For example, if you declare `DZ 10`, the assembler will generate 10 null bytes in the declared location.

You will need this to create memory buffers.

* INCBIN

This directive is used to embed a complete binary file in the ROM at the location where it was declared. During code generation, the assembler will find this directive and will load the requested file and output it to the output file. This is used to include bytes in the ROM, which will be used during execution, such as sprites, samples, or melodies.

This directive searches for files using the project folder as the base directory.

## Constants and Includes

The Assembler was designed to be simple. Therefore, don't expect to see advanced macro features like in other assemblers.

* .include

This directive is used to incorporate another text file in the location that was declared before any analysis of the assembly code. This allows you to predefined code from another file into the file that will be compiled.

This directive searches for files using the project folder as the base directory.

* .constant

This directive is used to create aliases for other types of tokens in the Assembly language. Tokens are small pieces of code, such as numbers, identifiers, symbols, and others. Constants accept only 1 token. So, you will probably use it to store repetitive values such as integers/immediates.
## Labels

One of the features found in any Assembly language is labels. Using Bambu as a reference, labels are memory address markers. Unlike other high-level languages, in Bambu Assembly, you use labels to declare which parts of the code you want to operate on.

When a label is declared, the assembler calculates how many bytes have been written to the final file up to that label. When the Bambu Machine processor starts execution, it receives the offset from the beginning of ROM to the location where you declared the label. In other words, the Bambu Machine only sees numbers/address.

Labels can contain letters, numbers, and characters such as periods (.) and underscores (_). They must not start with a number and must not include any other type of character besides those specified.

The label must always be followed by a colon (:), which will be used to save that address with the identifier you specified.

Labels can be passed to any V-type and RV-type instruction.

## Registers

The Bambu Machine processor has 8 registers, ranging from 0 to 7. They are the fundamental parts of execution and communication with the Terminal. Inevitably, you will be using it.

The assembler adds predefined constants to these registers:

* Register I: 0
* Register A: 1
* Register B: 2
* Register C: 3
* Register D: 4
* Register X: 5
* Register Y: 6
* Register Z: 7

You can use them either indexed ($0 or $5) or using predefined constants ($I or $X).

The XYZ registers are considered reserved registers. They are used by switches during execution.

The `$I` register is not a reserved register by Bambu Machine, but its focus is to be used as a status register, to store data about the context of the current execution, such as function callbacks, iterators, or others. You choose how you want to use it, the name it's just a hint.

## Instructions

Each instruction in Bambu Machine is exactly 4 bytes long. It can only support 31 opcodes, 8 registers from 0 to 7, and 20-bit immediate values (0 to 1048575).

Knowing that each instruction is exactly 4 bytes can be useful, considering that code and data reside in the same ROM. You are not expected to try to manipulate an instruction.

Each code instruction has operation types that are very important for you to know now:

* N-type instructions

These are instructions that do not receive any type of parameter.

* R-type instructions

These are instructions that require a type of register, either input or output.

* V-type instructions

These are instructions that require a type of value, whether from a memory address, immediate values, or registers.

* RI-type instructions

These instructions require two types of parameters: an input/output register (R) and an input 8-bit integer value (I).

* RV-type instructions

These instructions require two types of parameters: an input/output register (R) and an input/output value (V).

V and RV type instructions are extremely important. They can change their behavior depending on the type of instruction being executed.



## Instruction List

### `MOV (0x00)`

*Format*: RV

*Behavior*: Copies the value in `V` to register `R`.

*Example*: `MOV $X, 100`

### `LDB (0x01)`

*Format*: RV

*Behavior*: Copies an 8-bit (1 byte) number from the memory address in `V` to register `R`.

*Examples*: `LDB $X, #0000`, `LDB $X, $A`

### `LDR (0x02)`

*Format*: RV

*Behavior*: Copies a 16-bit (2 bytes) number from the memory address in `V` to register `R`.

*Examples*: `LDR $X, #0000`, `LDR $X, $A`

### `STB (0x03)`

*Format*: RV

*Behavior*: Copies an 8-bit (1 byte) number from register `R` to the memory address in `V`.

*Examples*: `STB $X, #0000`, `STB $X, $A`

### `STR (0x04)`

*Format*: RV

*Behavior*: Copies a 16-bit (2 bytes) number from register `R` to the memory address in `V`.

*Examples*: `STR $X, #0000`, `STR $X, $A`

### `PUSH (0x05)`

*Format*: V

*Behavior*: Pushes the value of `V` onto the stack.

*Examples*: `PUSH 1234`, `PUSH #0000`, `PUSH $A`

### `POP (0x06)`:

*Format*: R

*Behavior*: Removes a value from the stack and loads it into register `R`.

*Examples*: `POP $A`

### `GET (0x07)`

*Format*: RI

*Behavior*: Moves `I` slots back onto the stack and copies the value into register `R`.

*Examples*: `GET $A, 1`

### `ADD (0x08)`

*Format*: RV

*Behavior*: Take the value from `R` and the value from `V`, perform an addition, and save the result in `R`.

*Examples*: `ADD $A, 1`, `ADD $A, $B`

### `SUB (0x09)`

*Format*: RV

*Behavior*: Take the value from `R` and the value from `V`, perform a subtraction, and save the result in `R`.

*Examples*: `SUB $A, 1`, `SUB $A, $B`

### `MUL (0x0A)`

*Format*: RV

*Behavior*: Take the value from `R` and the value from `V`, perform a multiplication, and save the result in `R`.

*Examples*: `MUL $A, 1`, `MUL $A, $B`

### `DIV (0x0B)`

*Format*: RV

*Behavior*: Take the value of `R` and the value in `V`, perform a division, and save the result in `R`.

*Examples*: `DIV $A, 1`, `DIV $A, $B`

### `NEG (0x0C)`

*Format*: R

*Behavior*: Take the value of `R`, perform a negation operation, and save the result in `R`.

*Examples*: `NEG $A`

### `AND (0x0D)`

*Format*: RV

*Behavior*: Take the value of `R` and the value in `V`, perform a logical AND operation, and save the result in `R`.

*Examples*: `AND $A, 1`, `AND $A, $B`

### `OR (0x0E)`

*Format*: RV

*Behavior*: Take the value from `R` and the value from `V` and perform a logical OR operation and save the result in `R`.

*Examples*: `OR $A, 1`, `OR $A, $B`

### `XOR (0x0F)`

*Format*: RV

*Behavior*: Take the value from `R` and the value from `V` and perform a logical XOR operation and save the result in `R`.

*Examples*: `XOR $A, 1`, `XOR $A, $B`

### `SHL (0x10)`

*Format*: RV

*Behavior*: Take the value from `R` and the value from `V`, perform a Shift Left logical operation, and save the result in `R`.

*Examples*: `SHL $A, 1`, `SHL $A, $B`

### `SHR (0x11)`

*Format*: RV

*Behavior*: Take the value from `R` and the value from `V`, perform a Shift Right logical operation, and save the result in `R`.

*Examples*: `SHR $A, 1`, `SHR $A, $B`

### `JZE (0x12)`

*Format*: RV

*Behavior*: Skip `V` instructions if the value of register `R` is zero.

*Examples*: `JZE $A, 2`, `JZE $A, $B`

### `JNZ (0x13)`

*Format*: RV

*Behavior*: Skip `V` instructions if the value of register `R` is not zero.

*Examples*: `JNZ $A, 2`, `JNZ $A, $B`

### `JLT (0x14)`

*Format*: RV

*Behavior*: Skip `V` instructions if the value of register `R` is less than zero.

*Examples*: `JLT $A, 2`, `JLT $A, $B`

### `JLE (0x15)`

*Format*: RV

*Behavior*: Skip `V` instructions if the value of register `R` is less than or equal to zero.

*Examples*: `JLE $A, 2`, `JLE $A, $B`

### `JGT (0x16)`

*Format*: RV

*Behavior*: Skip `V` instructions if the value of register `R` is greater than zero.

*Examples*: `JGT $A, 2`, `JGT $A, $B`

### `JGE (0x17)`

*Format*: RV

*Behavior*: Skip `V` instructions if the value of register `R` is greater than or equal to zero.

*Examples*: `JGE $A, 2`, `JGE $A, $B`

### `JMP (0x18)`

*Format*: V

*Behavior*: Jump to the memory address in `V`.

*Examples*: `JMP MyLabel`, `JMP #000F`, `JMP 100`, `JMP $A`

### `CALL (0x19)`

*Format*: V

*Behavior*: Jump to the memory address in `V` and push the previous address onto the stack.

*Examples*: `CALL MyFunction`, `CALL #000F`, `CALL 100`, `CALL $A`

### `INT (0x1A)`

*Format*: V

*Behavior*: Call a terminal switch using the interrupt code in `V`, the result can be returned from the stack, and XYZ operators can be used.

*Examples*: `INT $A`, `INT 10`

### `RET (0x1B)`

*Format*: N

*Behavior*: Take the last value from the stack and jump to the memory address.

*Examples*: `RET`

### `HLT (0x1C)`

*Format*: N

*Behavior*: Terminate Terminal execution and close the program.

*Examples*: `HLT`
