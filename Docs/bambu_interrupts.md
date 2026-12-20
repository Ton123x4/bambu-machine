# Bambu Interrupts

## TERMINAL_TYPE (0x00)

* Parameters

    $X = Wide Character

* Description

    Add a character to the console

## TERMINAL_PRINT (0x01)

* Parameters

    $X = Memory address

* Description

    Write a message to the console using a null-terminated string.


## TERMINAL_PRINTN (0x02)

* Parameters

    $X = Memory address

    $Y = Memory length

* Description

    Write a message to the console using a memory address and the size in bytes.

## TERMINAL_CURSOR (0x03)

* Parameters

    $X = Boolean value

* Description

    Enable or disable the Terminal cursor rendering.

## TERMINAL_SCROLL (0x04)

* Description

    Ask the terminal to scroll one line.

## TERMINAL_CONTROL (0x05)

* Parameters

    $X = Control code

* Description

    Execute a terminal operation using a control code. This has the same behavior as string escapes.

## TERMINAL_UPDATE (0x06)

* Description

    Update the internal state of the Terminal. This will automatically render the frame buffer and update inputs. The cursor will be rendered on every update.

## TERMINAL_TITLE (0x07)

* Parameters

    $X = Memory address

* Description

    Update the terminal title. This will rename the window name.

## TERMINAL_CYCLES (0x08)

* Description

    Get the number of cycles executed. The value is returned on the stack.

## TERMINAL_SHUTDOWN (0x09)

* Description

    Request the Terminal shutdown, closing the application.

## SCREEN_SET_FORMAT (0x0A)

* Parameters

    $X = Texture Width

    $Y = Texture Height

* Description

    Defines the format of the texture that will be rendered.

## SCREEN_SET_OPACITY (0x0B)

* Parameters

    $X = Opacity level (0 to 255)

* Description

    Defines the opacity of the pixels, including isolated pixels. This affects all types of rendering, except the cursor.

## SCREEN_SET_IGNORE (0x0C)

* Parameters

    $X = Target Color ID

    $Y = Activate

* Description

    Defines which color should not be rendered. When a pixel of the specified color goes to rendering, it will not appear on the screen, as long as the Activate option ($Y) is marked as active.

## SCREEN_SET_SCALE (0x0D)

* Parameters

    $X = Scale number

* Description

    Defines the scale size of the rendered texture. When the texture is rendered, its size will be multiplied by $X.

## SCREEN_SET_DEFAULT (0x0E)

* Description

    Restores the pixel and texture settings to the internal defaults.

## SCREEN_PLOT_PIXEL (0x0F)

* Parameters

    $X = Position X

    $Y = Position Y

    $Z = Color ID

* Description

    Draw a pixel at position $X and $Y of the screen using the color in $Z.

## SCREEN_DRAW_TEXTURE (0x10)

* Parameters

    $X = Position X

    $Y = Position Y

    $Z = Memory Address

* Description

    Draw a sequence of pixels at position $X and $Y. This operation will use settings like format and scale.

## SCREEN_CLEAR (0x11)

* Parameters

    $X = Color ID

* Description

    Clear the entire screen with the color specified in $X.

## SCREEN_SCANLINE (0x12)

* Parameters

    $X = Boolean value

* Description

    Enable or disable the screen scanlines.

## SCREEN_RENDER (0x13)

* Description

    Do the rendering on the screen.

## SCREEN_PRESENT (0x14)

* Description

    Requests the screen update.

## AUDIO_PAUSE (0x15)

* Description

    Pause the audio playback.

## AUDIO_RESUME (0x16)

* Description

    Start the audio playback.

## AUDIO_VOLUME (0x17)

* Parameters

    $X = Volume number

* Description

    Defines the volume of the beep generation.

## AUDIO_FLUSH (0x18)

* Description

    Request the immediate release and conversion of the samples and release the audio stream buffer.

## AUDIO_CLEAR (0x19)

* Description

    Release all pending samples in the audio stream buffer.

## AUDIO_BEEP (0x1A)

* Parameters

    $X = Frequency

    $Y = Duration (ms)

* Description

    Emits a single beep for $Y ms.

## AUDIO_STREAM (0x1C)

* Parameters

    $X = Memory address (int16 array)

    $Y = Number of samples

* Description

    Copy 16-bit integer samples to the audio stream buffer. You need to provide an array where each sample is a signed 16-bit integer (2 bytes).

## INPUT_UPDATE (0x1D)

* Description

    Update the input state, and indicate to the terminal that the application is responding.

## INPUT_GET_INPUT (0x1E)

* Description

    Copy the input code and push it onto the stack.


## INPUT_GET_CHAR (0x1F)

* Description

    Copy the typed character and push it onto the stack.

## INPUT_CHECK_INPUT (0x20)

* Parameters

    $X = Input code

* Description

    Compare if the pressed input code is the same as the code in $X, and return the boolean value on the stack.

## INPUT_CHECK_CHAR (0x21)

* Parameters

    $X = Wide character

* Description

    Compare if the pressed character is the same as the character in $X, and return the boolean value on the stack.

## REGISTRY_FETCH (0x22)

* Parameters

    $X = String

    $Y = Create mode

* Description

    Get the index of an entry and return it on the stack. If $Y is set to true, it will enter Create mode, it will try to find a free slot and return the index. If it doesn't find the desired key or a free slot, it will return a negative (-1).

## REGISTRY_READ (0x23)

* Parameters

    $X = Entry Index

    $Y = Memory address

    $Z = Length

* Description

    Read $Z bytes from entry $X and copy them to the memory address $Y.

## REGISTRY_UPDATE (0x24)

* Parameters

    $X = Entry Index

    $Y = Memory address

    $Z = Length

* Description

    Write $Z bytes from the memory address $Y to entry $X.

## REGISTRY_DELETE (0x25)

* Parameters

    $X = Entry Index

* Description

    Deletes the entry $X from the registry.
