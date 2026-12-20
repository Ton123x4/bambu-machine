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
