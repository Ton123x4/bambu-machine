# Bambu Control Code

Inspired by the VT100, the Bambu Machine implements some of the common control codes of the most well-known terminal in the tech world, which Bambu was heavily inspired by. But, some adaptations and experiments were implemented.

## Escape formats:

Unlike the known standard called ANSI escape codes, the Bambu Machine has its own control code format.

```asm
MessageString:
    DB      "\e\5,240\1Hello, World!\e\2"    ; Cyan color
```

I know this can seem confusing sometimes, but it's just an experiment, for an internal project.

## Control codes

* CONFIRM_COMMAND (0x01)

    Ends the declaration of arguments for a command.

* RESET_COLORS (0x02)

    Resets the console colors to the internal default.

* RESET_FOREGROUND (0x03)

    Resets the console text color to the internal default.

* RESET_BACKGROUND (0x04)

    Resets the console text background color to the internal default.

* APPLY_FOREGROUND (0x05)

    *Format: \e\5,ColorID\1*

    Apply a console text color.

* APPLY_BACKGROUND (0x06)

    *Format: \e\6,ColorID\1*

    Apply a console text background color.

* INVERT_COLORS (0x07)
    
    *Format: \e\7*

    Inverts the console text and background colors.

* SHOW_CURSOR (0x08)
    
    *Format: \e\10*

    Enable the console cursor.

* HIDE_CURSOR (0x09)
    
    *Format: \e\11*

    Hide the console cursor.

* MOVE_CURSOR (0x0A)
    
    *Format: \e\12,Line,Column\1*

    Change the console cursor position.

* MOVE_CURSOR_UP (0x0B)
    
    *Format: \e\13,X\1*

    Move the cursor X lines up.

* MOVE_CURSOR_DOWN (0x0C)
    
    *Format: \e\14,X\1*

    Move the cursor X lines down.

* MOVE_CURSOR_LEFT (0x0D)
    
    *Format: \e\15,X\1*

    Move the cursor X columns to the left.

* MOVE_CURSOR_RIGHT (0x0E)
    
    *Format: \e\16,X\1*

    Move the cursor X columns to the right.

* ERASE_LINE (0x0F)
    
    *Format: \e\17*

    Erase from the current position to the end of the line.

* ERASE_SCREEN (0x10)
    
    *Format: \e\20*

    Erase from the current position to the end of the screen.

* CLEAR_LINE (0x11)
    
    *Format: \e\21*

    Clear the entire line.

* CLEAR_SCREEN (0x12)
    
    *Format: \e\22*

    Clear the entire screen.

* STORE_CURSOR (0x13)
    
    *Format: \e\23*

    Save the cursor position and attributes.

* RESTORE_CURSOR (0x14)
    
    *Format: \e\24*

    Restore the cursor position and attributes that were saved.

* RESET_CURSOR (0x15)
    
    *Format: \e\25*

    Restore the cursor position and attributes to the internal default.
