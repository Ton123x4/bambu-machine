# Your first Hello, World!

This documentation will teach you the basics of the Bambu Machine Assembly language. You will learn what the minimum code to start an experience is, errors that can happen, among other things.

You can get to know the Assembler instructions and directives better by reading [the Assembly language documentation](bambu_assembly.md).

You will also feel the need to read [the inputs documentation](bambu_inputs.md) and [the interrupts documentation](bambu_interrupts.md).

## The beginning

When you compile an assembly file, the Assembler will generate a single binary file with the bytecodes that the Bambu Machine will interpret. These files are called ROM (Read-only memory).

This file is not an executable for your operating system, it doesn't have the structures of a common executable, and it can't be executed on any processor other than Bambu.

Since there are no structures defining information about this binary file, like the entrypoint, symbols and others, the entire binary is just the bytes and instructions you defined in the Assembly file.

## Local memory

There is no kind of virtual RAM in the Bambu Machine, the binaries that are executed must do operations locally on their own image. This means that when they are loaded into the computer's memory, the first byte at address 0x0000 is executed. And all memory operations will always use the beginning of the binary file as the base offset.

Why is this relevant? Because when you create a data buffer, you will need to allocate it manually in the final binary file. You will see this in this tutorial.

## First message

Now, let's start with the first assembly file, which will display a message on the console.

First of all, we need to declare our first message that will be displayed on the Terminal.

```asm
MessageString:
    DB "Hello, World!", 0
```

When the Assembler finds the DB directive, it will output the bytes of this string directly into the final file. We are adding the byte 0 to indicate the end of our string.

Now, we will get the address of MessageString, save it in register $X ($5) and invoke interrupt #1 (TERMINAL_PRINT), which is responsible for displaying messages on the console.

```asm
MainGame:
    MOV     $X, MessageString
    INT     #1
    HLT
    
MessageString:
    DB "Hello, World!", 0
```

Done, now we can start compiling the program, using the `bambu-build` assembler and then running it using the terminal.

```sh
bambu-build -i main.asm
bambu-machine main.bin
```

Did you notice anything? I couldn't see anything. This is happening because after the execution, we are using the `HLT` instruction, which is responsible for immediately ending the execution. To keep the Terminal active after the message, we need to make a loop.

```asm
MainGame:
    MOV     $X, MessageString
    INT     #1
MainLoop:
    JMP     MainLoop

MessageString:
    DB "Hello, World!", 0
```

Ihh, it happened again. I'm so sorry, I forgot to tell you one more detail about the execution. When you do any kind of rendering, be it displaying graphics, text, or others, it is not rendered until you make a render or update request.

Going into detail, when you make a render request (SCREEN_RENDER, #13), the screen is rendered, and the screen update is requested with SCREEN_PRESENT (#14). However, it is still necessary to make an input update request (INPUT_UPDATE, #1D). This is necessary to indicate that the application is responding to inputs.

Since we are doing a simple render, we can use interrupt #6 (TERMINAL_UPDATE), which will automatically render the frame buffer and update the internal states, including the inputs.

```asm
MainGame:
    MOV     $X, MessageString
    INT     #1
MainLoop:
    INT     #6
    JMP     MainLoop

MessageString:
    DB "Hello, World!", 0
```

Done. You just displayed your first message on the Bambu Machine. How do you feel now? But, there is still one detail, you probably won't be able to close the window without forcing it to quit again. This happens because, even though we update the Terminal to indicate that we are receiving the inputs, we are not doing any input analysis.

There are several types of switches to get input information, but for this goal, we need to check if an input called SHUTDOWN (code #2) was requested, using the INPUT_CHECK_INPUT (#20) interrupt.

This interrupt will return a boolean value on the stack, indicating whether it was requested or not.

```asm
MainGame:
    MOV     $X, MessageString
    INT     #1
MainLoop:
    MOV     $X, #2  ; SHUTDOWN input code
    INT     #20
    POP     $I
    JZE     $I, 1
    JMP     MainExit
    INT     #6
    JMP     MainLoop
MainExit:
    HLT

MessageString:
    DB "Hello, World!", 0
```

What is happening? After we call the interrupt, we are getting the result of the operation from the stack, then we are checking if the value in register $I is zero. If the value is zero, the next instruction will be skipped, if not a JUMP will happen to the MainExit address, which will end the execution.

Now, when you run it, you will see that our application is responding to the shutdown input.

## Information about organization

Maybe you are wondering, can I put the string at the beginning of the file? You can put it wherever you want, even in the middle of the code. This is just simplicity and organization. But, if you do something like this:

```asm
MessageString:
    DB "Hello, World!", 0

MainGame:
    MOV     $X, MessageString
    INT     #1
MainLoop:
    MOV     $X, #2  ; SHUTDOWN input code
    INT     #20
    POP     $I
    JZE     $I, 1
    JMP     MainExit
    INT     #6
    JMP     MainLoop
MainExit:
    HLT
```

Even though the Assembler allows you to compile code like this, the execution will throw an error, probably code 8. This happens because the Bambu Machine processor executes instruction by instruction, in this case, it always reads 4 bytes per instruction. In this code, the first 4 bytes executed are exactly "Hell", indicating that an infernal failure just happened.

Now, you need to think, how will you be able to do this kind of organization if the Terminal always starts reading at the beginning of the file? Using the JMP instruction!

```asm
    JMP     MainGame

MessageString:
    DB "Hello, World!", 0

MainGame:
    MOV     $X, MessageString
    INT     #1
MainLoop:
    MOV     $X, #2  ; SHUTDOWN input code
    INT     #20
    POP     $I
    JZE     $I, 1
    JMP     MainExit
    INT     #6
    JMP     MainLoop
MainExit:
    HLT
```

## My first sprite!

Now that we made our first rendering and with a really cool little sound? This will be the last tutorial to end this documentation. I hope you like it:

In the Bambu Machine, you don't need to copy sprites or bitmaps to some special memory. Your ROM file is already the memory that will be used by the terminal.

Sprites are called textures in our terminal. Each pixel is an 8-bit number that stores the Color ID of the color you want to use, just like we used in the strings.

```asm
HeartSprite:
    DB      #00, #0D, #00, #0D, #00,
            #0D, #0D, #0D, #0D, #0D,
            #0D, #0D, #0D, #0D, #0D,
            #00, #0D, #0D, #0D, #00,
            #00, #00, #0D, #00, #00
```

We declared an array of 25 bytes. It represents a 5x5 sprite, with the black and red colors.

Now, we need to draw it on the screen. For that, we will use the SCREEN_DRAW_TEXTURE (#10) interrupt, providing the position X in $X, the position Y in $Y and the memory address of the texture in $Z. It will draw the sequence of pixels using the format and scale settings.

Before anything else, a detail that needs to be added. For the image to be rendered correctly, we also need to tell the Terminal what the format of our texture is.

For that we will also need to use the SCREEN_SET_FORMAT (#0A) interrupt, providing the width and height in the XY registers.

```asm
    JMP     MainGame

HeartSprite:
    DB      #00, #0D, #00, #0D, #00,
            #0D, #0D, #0D, #0D, #0D,
            #0D, #0D, #0D, #0D, #0D,
            #00, #0D, #0D, #0D, #00,
            #00, #00, #0D, #00, #00

MainGame:
    MOV     $X, 5
    MOV     $Y, 5
    INT     #0A

    MOV     $X, 0
    MOV     $Y, 0
    MOV     $Z, HeartSprite
    INT     #10

MainLoop:
    MOV     $X, #2  ; SHUTDOWN input code
    INT     #20
    POP     $I
    JZE     $I, 1
    JMP     MainExit
    INT     #6
    JMP     MainLoop

MainExit:
    HLT
```

Done, now we will compile and run, and we will see... a mini...mini....micro heart on the screen. I know, it's disappointing, you will have to draw a heart 50x bigger than our 25 bytes. That would be it, if there wasn't an interrupt called SCREEN_SET_SCALE (#0D) that configures the Terminal to scale our texture before rendering.

```asm
    JMP     MainGame

HeartSprite:
    DB      #00, #0D, #00, #0D, #00,
            #0D, #0D, #0D, #0D, #0D,
            #0D, #0D, #0D, #0D, #0D,
            #00, #0D, #0D, #0D, #00,
            #00, #00, #0D, #00, #00

MainGame:
    MOV     $X, 5
    MOV     $Y, 5
    INT     #0A

    MOV     $X, 50
    INT     #0D

    MOV     $X, 0
    MOV     $Y, 0
    MOV     $Z, HeartSprite
    INT     #10

MainLoop:
    MOV     $X, #2  ; SHUTDOWN input code
    INT     #20
    POP     $I
    JZE     $I, 1
    JMP     MainExit
    INT     #6
    JMP     MainLoop

MainExit:
    HLT
```

Perfect. We just rendered our heart on the screen. But I think it can still be improved. How about allowing the player to control where our heart goes? We can do that using an interrupt we already used, INPUT_CHECK_INPUT (#20). We will check if the user pressed the arrow keys to allow them to move the heart across the screen.

The inputs we will need are INPUT_UP (12), INPUT_DOWN (13), INPUT_LEFT (14) and INPUT_RIGHT (15).

We will create two memory addresses where we will globally save the current position of our heart, and we will move its rendering into the MainLoop.

For each render, we must clear the screen with the black color using the SCREEN_CLEAR (#11) interrupt.

```asm
    JMP     MainGame

HeartSprite:
    DB      #00, #0D, #00, #0D, #00,
            #0D, #0D, #0D, #0D, #0D,
            #0D, #0D, #0D, #0D, #0D,
            #00, #0D, #0D, #0D, #00,
            #00, #00, #0D, #00, #00

X_Position:
    DW      0

Y_Position:
    DW      0

MainGame:
    MOV     $X, 5
    MOV     $Y, 5
    INT     #0A

    MOV     $X, 50
    INT     #0D

MainLoop:
    MOV     $X, 0 ; Black color
    INT     #11

    LDR     $X, X_Position
    LDR     $Y, Y_Position
    MOV     $Z, HeartSprite
    INT     #10

    MOV     $X, 12  ; INPUT_UP input code
    INT     #20
    POP     $I
    JZE     $I, 3   ; Skip three instructions
    LDR     $A, Y_Position
    SUB     $A, 5
    STR     $A, Y_Position

    MOV     $X, 13  ; INPUT_DOWN input code
    INT     #20
    POP     $I
    JZE     $I, 3   ; Skip three instructions
    LDR     $A, Y_Position
    ADD     $A, 5
    STR     $A, Y_Position

    MOV     $X, 14  ; INPUT_LEFT input code
    INT     #20
    POP     $I
    JZE     $I, 3   ; Skip three instructions
    LDR     $A, X_Position
    SUB     $A, 5
    STR     $A, X_Position

    MOV     $X, 15  ; INPUT_RIGHT input code
    INT     #20
    POP     $I
    JZE     $I, 3   ; Skip three instructions
    LDR     $A, X_Position
    ADD     $A, 5
    STR     $A, X_Position

    MOV     $X, #2  ; SHUTDOWN input code
    INT     #20
    POP     $I
    JZE     $I, 1
    JMP     MainExit
    INT     #6
    JMP     MainLoop

MainExit:
    HLT

```

Done, our heart can now go wherever it wants. But, one thing you may have noticed is that the code got long and very repetitive. Long code for simple operations is common in Assembly language, but repetition is not, we need to fix this. This is where you will see the introduction to the processing directives.

```asm
.constant HEART_SCALE 50
.constant HEART_FORMAT 5
.constant HEART_SPEED 5

.constant SCREEN_COLOR 0

.constant INPUT_UP          12
.constant INPUT_DOWN        13
.constant INPUT_LEFT        14
.constant INPUT_RIGHT       15
.constant INPUT_SHUTDOWN    2

.constant INT_SET_FORMAT        10  ; Hexadecimal: 0x0A
.constant INT_SET_SCALE         13  ; Hexadecimal: 0x0D
.constant INT_RENDER_TEXTURE    16  ; Hexadecimal: 0x10
.constant INT_CLEAR_SCREEN      17  ; Hexadecimal: 0x11
.constant INT_CHECK_INPUT       32  ; Hexadecimal: 0x20

    JMP     MainGame

HeartSprite:
    DB      #00, #0D, #00, #0D, #00,
            #0D, #0D, #0D, #0D, #0D,
            #0D, #0D, #0D, #0D, #0D,
            #00, #0D, #0D, #0D, #00,
            #00, #00, #0D, #00, #00

X_Position:
    DW      0

Y_Position:
    DW      0

MainGame:
    MOV     $X, HEART_FORMAT
    MOV     $Y, HEART_FORMAT
    INT     INT_SET_FORMAT

    MOV     $X, HEART_SCALE
    INT     INT_SET_SCALE

MainLoop:
    CALL    ClearScreen
    CALL    RenderHeartSprite

    PUSH    INPUT_UP
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    Y_Position_Decrement

    PUSH    INPUT_DOWN
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    Y_Position_Increment

    PUSH    INPUT_LEFT
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    X_Position_Decrement

    PUSH    INPUT_RIGHT
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    X_Position_Increment

    PUSH    INPUT_SHUTDOWN
    CALL    CheckUserInput
    JZE     $A, 1
    JMP     MainExit

    INT     #6
    JMP     MainLoop

MainExit:
    HLT

CheckUserInput:
    POP     $I      ; Saving the return address
    POP     $X
    INT     INT_CHECK_INPUT
    POP     $A      ; Saving the result in A
    PUSH    $I
    RET

Y_Position_Increment:
    POP     $I
    LDR     $A, Y_Position
    ADD     $A, HEART_SPEED
    STR     $A, Y_Position
    PUSH    $I
    RET

Y_Position_Decrement:
    POP     $I
    LDR     $A, Y_Position
    SUB     $A, HEART_SPEED
    STR     $A, Y_Position
    PUSH    $I
    RET

X_Position_Increment:
    POP     $I
    LDR     $A, X_Position
    ADD     $A, HEART_SPEED
    STR     $A, X_Position
    PUSH    $I
    RET

X_Position_Decrement:
    POP     $I
    LDR     $A, X_Position
    SUB     $A, HEART_SPEED
    STR     $A, X_Position
    PUSH    $I
    RET

RenderHeartSprite:
    POP     $I
    LDR     $X, X_Position
    LDR     $Y, Y_Position
    MOV     $Z, HeartSprite
    INT     INT_RENDER_TEXTURE
    PUSH    $I
    RET

ClearScreen:
    POP     $I
    MOV     $X, SCREEN_COLOR
    INT     INT_CLEAR_SCREEN
    PUSH    $I
    RET

```

I believe now the organization is easier to understand. Now, we only need to add one tiny little thing. How about we emit some sound as soon as the heart is moved? There are several ways you can do this. But in this tutorial, I will use simple beeps.


```asm
.constant HEART_SCALE 50
.constant HEART_FORMAT 5
.constant HEART_SPEED 5

.constant SCREEN_COLOR 0

.constant INPUT_UP          12
.constant INPUT_DOWN        13
.constant INPUT_LEFT        14
.constant INPUT_RIGHT       15
.constant INPUT_SHUTDOWN    2

.constant INT_SET_FORMAT        10  ; Hexadecimal: 0x0A
.constant INT_SET_SCALE         13  ; Hexadecimal: 0x0D
.constant INT_RENDER_TEXTURE    16  ; Hexadecimal: 0x10
.constant INT_CLEAR_SCREEN      17  ; Hexadecimal: 0x11
.constant INT_CHECK_INPUT       32  ; Hexadecimal: 0x20
.constant INT_EMIT_BEEP         26  ; Hexadecimal: 0x1A

    JMP     MainGame

HeartSprite:
    DB      #00, #0D, #00, #0D, #00,
            #0D, #0D, #0D, #0D, #0D,
            #0D, #0D, #0D, #0D, #0D,
            #00, #0D, #0D, #0D, #00,
            #00, #00, #0D, #00, #00

X_Position:
    DW      0

Y_Position:
    DW      0

MainGame:
    MOV     $X, HEART_FORMAT
    MOV     $Y, HEART_FORMAT
    INT     INT_SET_FORMAT

    MOV     $X, HEART_SCALE
    INT     INT_SET_SCALE
    

MainLoop:
    CALL    ClearScreen
    CALL    RenderHeartSprite

    PUSH    INPUT_UP
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    Y_Position_Decrement

    PUSH    INPUT_DOWN
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    Y_Position_Increment

    PUSH    INPUT_LEFT
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    X_Position_Decrement

    PUSH    INPUT_RIGHT
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    X_Position_Increment

    PUSH    INPUT_SHUTDOWN
    CALL    CheckUserInput
    JZE     $A, 1
    JMP     MainExit

    INT     #6
    JMP     MainLoop

MainExit:
    HLT

CheckUserInput:
    POP     $I      ; Saving the return address
    POP     $X
    INT     INT_CHECK_INPUT
    POP     $A      ; Saving the result in A
    PUSH    $I
    RET

Y_Position_Increment:
    POP     $I
    LDR     $A, Y_Position
    ADD     $A, HEART_SPEED
    STR     $A, Y_Position
    PUSH    $I
    CALL    PlaySong
    RET

Y_Position_Decrement:
    POP     $I
    LDR     $A, Y_Position
    SUB     $A, HEART_SPEED
    STR     $A, Y_Position
    PUSH    $I
    CALL    PlaySong
    RET

X_Position_Increment:
    POP     $I
    LDR     $A, X_Position
    ADD     $A, HEART_SPEED
    STR     $A, X_Position
    PUSH    $I
    CALL    PlaySong
    RET

X_Position_Decrement:
    POP     $I
    LDR     $A, X_Position
    SUB     $A, HEART_SPEED
    STR     $A, X_Position
    PUSH    $I
    CALL    PlaySong
    RET

RenderHeartSprite:
    POP     $I
    LDR     $X, X_Position
    LDR     $Y, Y_Position
    MOV     $Z, HeartSprite
    INT     INT_RENDER_TEXTURE
    PUSH    $I
    RET

ClearScreen:
    POP     $I
    MOV     $X, SCREEN_COLOR
    INT     INT_CLEAR_SCREEN
    PUSH    $I
    RET

PlaySong:
    POP     $I
    MOV     $X, 300     ; Frequency
    MOV     $Y, 20      ; 20ms
    INT     INT_EMIT_BEEP

    MOV     $X, 400
    MOV     $Y, 20
    INT     INT_EMIT_BEEP

    PUSH    $I
    RET

```

This is our final code. But, I think it can still be improved a lot. The file got very big. What if we split it into smaller files? That would make navigating the code much easier.

*File: heart_sprite.asm*:

```asm
DB  #00, #0D, #00, #0D, #00,
    #0D, #0D, #0D, #0D, #0D,
    #0D, #0D, #0D, #0D, #0D,
    #00, #0D, #0D, #0D, #00,
    #00, #00, #0D, #00, #00
```

*File: main_constants.asm*:

```asm
.constant HEART_SCALE 50
.constant HEART_FORMAT 5
.constant HEART_SPEED 5

.constant SCREEN_COLOR 0

.constant INPUT_UP          12
.constant INPUT_DOWN        13
.constant INPUT_LEFT        14
.constant INPUT_RIGHT       15
.constant INPUT_SHUTDOWN    2

.constant INT_SET_FORMAT        10  ; Hexadecimal: 0x0A
.constant INT_SET_SCALE         13  ; Hexadecimal: 0x0D
.constant INT_RENDER_TEXTURE    16  ; Hexadecimal: 0x10
.constant INT_CLEAR_SCREEN      17  ; Hexadecimal: 0x11
.constant INT_CHECK_INPUT       32  ; Hexadecimal: 0x20
.constant INT_EMIT_BEEP         26  ; Hexadecimal: 0x1A
```

*File: main_header.asm*:

```asm
    CALL    MainSetup
InternalLoop:
    CALL    ClearScreen
    CALL    MainLoop
    PUSH    INPUT_SHUTDOWN
    CALL    CheckUserInput
    JZE     $A, 1
    JMP     MainExit
    INT     #6
    JMP     InternalLoop

MainExit:
    HLT

CheckUserInput:
    POP     $I      ; Saving the return address
    POP     $X
    INT     INT_CHECK_INPUT
    POP     $A      ; Saving the result in A
    PUSH    $I
    RET

ClearScreen:
    POP     $I
    MOV     $X, SCREEN_COLOR
    INT     INT_CLEAR_SCREEN
    PUSH    $I
    RET
```

*File: main_game.asm*:

```asm
.include "main_constants.asm"
.include "main_header.asm"

HeartSprite:
    .include "heart_sprite.asm"

X_Position:
    DW      0

Y_Position:
    DW      0

MainSetup:
    MOV     $X, HEART_FORMAT
    MOV     $Y, HEART_FORMAT
    INT     INT_SET_FORMAT

    MOV     $X, HEART_SCALE
    INT     INT_SET_SCALE

    RET

MainLoop:
    CALL    RenderHeartSprite

    PUSH    INPUT_UP
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    Y_Position_Decrement

    PUSH    INPUT_DOWN
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    Y_Position_Increment

    PUSH    INPUT_LEFT
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    X_Position_Decrement

    PUSH    INPUT_RIGHT
    CALL    CheckUserInput
    JZE     $A, 1
    CALL    X_Position_Increment
    RET

Y_Position_Increment:
    POP     $I
    LDR     $A, Y_Position
    ADD     $A, HEART_SPEED
    STR     $A, Y_Position
    PUSH    $I
    CALL    PlaySong
    RET

Y_Position_Decrement:
    POP     $I
    LDR     $A, Y_Position
    SUB     $A, HEART_SPEED
    STR     $A, Y_Position
    PUSH    $I
    CALL    PlaySong
    RET

X_Position_Increment:
    POP     $I
    LDR     $A, X_Position
    ADD     $A, HEART_SPEED
    STR     $A, X_Position
    PUSH    $I
    CALL    PlaySong
    RET

X_Position_Decrement:
    POP     $I
    LDR     $A, X_Position
    SUB     $A, HEART_SPEED
    STR     $A, X_Position
    PUSH    $I
    CALL    PlaySong
    RET

RenderHeartSprite:
    POP     $I
    LDR     $X, X_Position
    LDR     $Y, Y_Position
    MOV     $Z, HeartSprite
    INT     INT_RENDER_TEXTURE
    PUSH    $I
    RET

PlaySong:
    POP     $I
    MOV     $X, 300     ; Frequency
    MOV     $Y, 20      ; 20ms
    INT     INT_EMIT_BEEP
    MOV     $X, 400
    MOV     $Y, 20
    INT     INT_EMIT_BEEP
    PUSH    $I
    RET
```

For the compilation to work, you will need to provide the Assembler with the search path for the include files. You can do it like this:

```sh
bambu-build -i main_game.asm -p ./
```

Done. We have reached the end of our great journey of creating our first "Hello, World!".
