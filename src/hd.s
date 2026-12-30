# In-place display changes for English Pharaoh Gold 2.1.0.0 (x86).
# Each block fits in a game routine. All calls still target game addresses.
# tools/assemble_hd.py builds the byte table used by the C++ DLL.
.intel_syntax noprefix
.code32
.text
.equ origin, 0x40765e
.ifdef UHD
.equ width, 3840
.equ height, 2160
.else
.equ width, 1920
.equ height, 1080
.endif
.equ right_shift, width-1024
.equ menuX, (width-640)/2
.equ menuY, (height-480)/2
.equ cell, 60                   # 58 pixels of art plus two pixels of spacing
.equ columns, (width-180)/cell
.equ rows, 1 + (height-30)/15
.equ expanded, columns*cell-2
.equ collapsed, expanded+2*cell
.equ trim, expanded+162
.equ inset, (width-1184)/2      # leave 16 pixels for horizontal panning
.equ mapTop, (height-1584-114)/2 # likewise vertically at 4K, allowing for the controls
.equ draw, 0x53e590             # thiscall, three stack arguments
.equ screenWidth, 0xe38db0
.equ graphics, 0xf55bb0
.equ panels, 0xf567e4

# Symbols delimit the changes. Padding between them is never installed.
.macro begin name, va
.org \va-origin
edit_\name:
.endm
.macro finish name
end_\name:
.endm
.macro shortValue name, va, value
begin \name, \va
.short \value
finish \name
.endm

# The map source rectangle subtracts two side margins for its width.
# The absolute right edge for mouse input subtracts only the right margin.
# Likewise the bottom edge excludes just the 130-pixel bottom panel.
.macro edge name, va
begin \name, \va
    nop
    nop
finish \name
.endm
edge placementRight,  0x40765e
edge placementBottom, 0x40768b
begin selectRight, 0x4078a7
    mov eax, edi
    nop
finish selectRight
edge selectBottom, 0x4078df

# Editor monument and era lists have separate hard-coded mode 3 origins.
shortValue monumentX, 0x40cad2, menuX+110
shortValue monumentY, 0x40cad7, menuY+140
shortValue eraX,      0x40cbec, menuX+110
shortValue eraY,      0x40cbf1, menuY+140

.ifdef UHD
# The 143-row camera outline is taller than the 111-pixel minimap.
# Intersect the actual camera bounds with the minimap before the game's
# outline primitive, which clips against the entire display. EBX and EBP
# still contain the minimap's left and top coordinates.
begin minimap, 0x43ed79
    mov edi, 0x70e430
    mov eax, [edi+0x44]         # camera row
    sub eax, [edi-0x58]         # first minimap row
    add eax, ebp
    mov ecx, [edi+0x48]         # camera column
    sub ecx, [edi-0x54]         # first minimap column
    lea ecx, [ebx+ecx*2]
    mov esi, [edi+0x30]         # camera height
    mov edx, [edi+0x34]
    add edx, edx                # camera width
    cmp dword ptr [0x6fdc50], 0
    je clipMini
    cmp dword ptr [0x605a3c], 1
    jne clipMini
    sub edx, 4                  # retain the editor's viewport adjustment
    sub esi, 6
clipMini:
    add esi, eax
    add edx, ecx
    cmp eax, ebp
    cmovl eax, ebp
    cmp ecx, ebx
    cmovl ecx, ebx
    cmp esi, [edi-0x68]         # minimap bottom
    cmovg esi, [edi-0x68]
    cmp edx, [edi-0x64]         # minimap right
    cmovg edx, [edi-0x64]
    sub esi, eax
    jle miniDone
    sub edx, ecx
    jle miniDone
    push 0xe70b
    push esi
    push edx
    push eax
    push ecx
    call 0x4cd680
    add esp, 20
miniDone:
    # Restore the full display clip (bottom, top, right, left).
    cld
    mov edi, 0xd3b550
    mov esi, screenWidth-4      # height followed by width
    xor eax, eax
    movsd
    stosd
    movsd
    stosd
    pop edi
    pop esi
    pop ebp
    pop ebx
    add esp, 0x2c
    ret
finish minimap
.endif

# Mode 3 has two paths. Both feed the stock stride, clipping, centering,
# surface allocation and DirectDraw mode selection code.
shortValue bootWidth,    0x4cfa0a, width
shortValue bootHeight,   0x4cfa0f, height
shortValue switchWidth,  0x4cfda3, width
shortValue switchHeight, 0x4cfdad, height

# The Egyptian name labels already follow the centered 640x480 menu.
# The separate mouse dispatcher still expects an absolute panel origin.
shortValue nameHitX, 0x4d81af, menuX+110
shortValue nameHitY, 0x4d81b4, menuY+30

# Kingdom view and map editor apply the same bounds in seven input paths.
edge mapRight,    0x4d9b35
edge mapBottom,   0x4d9b5a
edge tool1Right,  0x4da35a
edge tool1Bottom, 0x4da386
edge tool2Right,  0x4da809
edge tool2Bottom, 0x4da835
edge tool3Right,  0x4dabee
edge tool3Bottom, 0x4dac1a
edge tool4Right,  0x4db0bf
edge tool4Bottom, 0x4db0ed
edge tool5Right,  0x4db610
edge tool5Bottom, 0x4db63d
edge tool6Right,  0x4dbb8a
edge tool6Bottom, 0x4dbbb6

# The city renderer shares these tile counts with scrolling and hit testing.
.ifdef UHD
# PUSH imm8 sign-extends 143. Subtract the mode width to clear AX on
# a match, then load AL and push the full register. The game has already
# loaded the zero-extended screen width into EAX. Keep the stock fallbacks.
begin collapsedGrid, 0x4ddee7
    sub ax, width
    push 30
    push 58
    jne 1f
    mov al, rows
    push eax
    push columns+2
    jmp 1f+4
1:
finish collapsedGrid
begin expandedGrid, 0x4ddf3d
    sub ax, width
    jne 1f
    push 30
    push 58
    mov al, rows
    push eax
    push columns
    jmp 1f+8
1:
finish expandedGrid
.else
shortValue collapsedMode, 0x4ddee8, width
begin collapsedGrid, 0x4ddef3
.byte rows, 0x6a, columns+2
finish collapsedGrid
shortValue expandedMode, 0x4ddf3e, width
begin expandedGrid, 0x4ddf49
.byte rows, 0x6a, columns
finish expandedGrid
.endif

# The original routine only writes the two sidebar anchors. Reset the
# Kingdom inset as well when switching back to 640 or 800 pixels.
begin layout, 0x51e930
    mov eax, [screenWidth]
    push 16
    pop edx
    mov ecx, 478
.ifdef UHD
    cmp ax, 640
    je smallMap
    add ecx, 120
    cmp ax, 800
    je smallMap
    sub eax, width
    jne done
    mov cx, expanded
    mov dx, inset
    mov al, mapTop
    jmp store
smallMap:
    mov eax, edx
store:
    # The 1200x1600 Kingdom bitmap is smaller than the 4K surface.
    # The game subtracts both margins before clamping the scroll offsets.
    mov [0x5d2a1c], eax
    add eax, 114
    mov [0x5d2a20], eax
.else
    cmp eax, 640
    je store
    add ecx, 120
    cmp eax, 800
    je store
    cmp eax, width
    jne done
    mov cx, expanded
    mov dx, inset
store:
.endif
    mov [0x5d2a18], edx
    mov [0xf53f64], ecx
    add ecx, 120
    mov [0xf53f60], ecx
    call optionLabel
done:
    ret

.ifndef UHD
# Draw the lower part first so the top of the second strip is hidden.
drawTrim:
    mov eax, height-768
    call trimAtY
    xor eax, eax
    jmp trimAtY
.endif
finish layout

begin border, 0x51e995
    cmp eax, width
    jne smallTrim
    call drawTrim
    jmp noFill
smallTrim:
    cmp eax, 800
    jne noFill
    call 0x537100
noFill:
# All supported city grids now reach the last scanline. The original black
# fill for the unused space below the 1024 grid would cover nine terrain rows.
    mov eax, [0x605a3c]
    jmp 0x51e9eb

# The collapsed panel is transparent one pixel farther left than its arrow.
# Borrow the adjacent column of the rendered button in either 16-bit format.
arrowEdge:
    mov ecx, [0xf53f78]
    jecxz arrowDone
    push eax
    mov edx, [0xe38d94]
    imul ecx, edx, 30
    add ecx, [0xe92e18]
    mov eax, [0xf53f60]
    lea eax, [ecx+eax*2+16]
    push 20
    pop ecx
copyPixel:
    push word ptr [eax+2]
    pop word ptr [eax]
    add eax, edx
    loop copyPixel
    pop eax
arrowDone:
    ret
finish border

# The upper 450 pixels of each sidebar contain the original controls.
# Continue the lower stone relief to the floor without repeating controls.
# The same game entry point refreshes the header and controls afterwards.
begin sidebar, 0x51ea62
    call arrowEdge
    cmp eax, 800
    je panel
    cmp eax, width
    jne 0x51ec70
panel:
    push esi
    push edi
    mov esi, [panels]
    add esi, 4
    cmp eax, 800
    jne side
    add esi, 2
side:
    mov edi, [0xf53f64]
    cmp dword ptr [0xf53f78], 0
    je base
    inc esi
    add edi, 120
base:
    cmp eax, width
    jne smallPanel
    call lowerHD
    jmp refresh
smallPanel:
    mov eax, 480
    call panelAtY
refresh:
    pop edi
    pop esi
    jmp 0x51ec70

# Each relief is 285 pixels tall. Keep a complete carving at the floor.
lowerHD:
.ifdef UHD
    mov eax, 480
nextPanel:
    push eax
    call panelAtY
    pop eax
    # Six panels overlap by six pixels along their stone borders.
    add eax, (height-285-480)/5
    cmp eax, height-285
    jb nextPanel
.else
    mov eax, height-2*285
    call panelAtY
    mov eax, 480
    call panelAtY
    mov eax, height-285
.endif
panelAtY:
    push eax
    push edi
    push esi
    mov ecx, graphics
    call draw
    ret

# The English display menu stores group 42 in a writable text buffer.
# Confirm the exact original entry and retain its 21-byte length and NUL.
# Only this in-memory label changes. No resource file is opened by the mod.
optionLabel:
    push esi
    push edi
    mov edi, [0xe36c70]
    test edi, edi
    jz labelDone
    cmp dword ptr [0xe34c38+42*8], 30626
    jne labelDone
    add edi, 30712
    mov esi, offset oldLabel
    push 22
    pop ecx
    cld
    repe cmpsb
    jne labelDone
    sub edi, 22
    mov cl, 21
    rep movsb
labelDone:
    pop edi
    pop esi
    ret
oldLabel:
    .asciz "1024 x 768 resolution"
newLabel:
.ifdef UHD
    .ascii "3840 x 2160  (4K UHD)"
.else
    .ascii "1920 x 1080 (Full HD)"
.endif
.if (. - newLabel) != 21
    .error "Display label must fit the original text entry exactly"
.endif

# The game has already locked a 16-bit display surface for the current draw.
clearMatte:
    pushad
    mov edi, [0xe92e18]
    mov ecx, width*height/2
    xor eax, eax
    cld
    rep stosd
    popad
    ret
finish sidebar

# The mission editor uses a separate group of external panel images.
begin editorPanel, 0x51ebab
    push esi
    push edi
    mov esi, [0xf55c64]
    mov edi, [0xf53f64]
    inc esi
    cmp eax, width
    jne editorSmall
    inc esi
    call lowerHD
    jmp editorDone
editorSmall:
    cmp eax, 800
    jne editorDone
    mov eax, 480
    call panelAtY
editorDone:
    pop edi
    pop esi
    jmp 0x51ebee
finish editorPanel

# Move the three status fields together with the hot zones read at 406250.
shortValue statusMode,    0x51f4a8, width
shortValue fundsLabel,    0x51f4c5, 495+right_shift
shortValue fundsHit,      0x51f4d2, 493+right_shift
shortValue peopleHit,     0x51f4dc, 637+right_shift
shortValue dateHit,       0x51f4e6, 885+right_shift
shortValue fundsValue,    0x51f517, 501+right_shift
shortValue peopleLabel,   0x51f54a, 645+right_shift
shortValue peopleValue,   0x51f583, 651+right_shift
shortValue month,         0x51f5b8, 883+right_shift
shortValue year,          0x51f5cc, 883+right_shift
shortValue slideMode,     0x51fe11, width
shortValue slideClip,     0x51fe1d, trim
# During a transition the stationary narrow panel sits behind the moving one.
# The caller already set the right clip edge and ESI has the animation offset.
begin slideBase, 0x51ff39
    cmp eax, width
    jne 0x51ff79
    push edi
    push esi
    mov edi, [0xf53f60]
    mov esi, [panels]
    add esi, 5
    call lowerHD
    mov edi, [0xf53f64]
    add edi, [esp]
    dec esi
    call lowerHD
    pop esi
    pop edi
    jmp 0x51ffc1
finish slideBase

# Draw the family name panel under its labels and 43 hit targets.
shortValue namePanelX, 0x520d0c, menuX+110
shortValue namePanelY, 0x520d11, menuY+30

# The Kingdom view reads the shared inset for drawing, panning and clicks.
begin mapMatte, 0x52f8d1
    call kingdomFrame
finish mapMatte

# Preserve the stock crops for the 640 and 800 modes. The HD top strip
# repeats the original panel texture with the bevel at the right edge.
begin topBar, 0x536670
    mov eax, [screenWidth]
    mov edx, -360
    cmp ax, 640
    je barAtX
    add edx, 120
    cmp ax, 800
    je barAtX
    cmp ax, width
    jne barDone
    xor edx, edx
.ifdef UHD
nextBar:
    push edx
    call barAtX
    pop edx
    # Only the last strip should show the blank lip above the sidebar.
    add edx, (trim-1000)/4
    cmp edx, trim-1000
    jb nextBar
.else
    call barAtX
    mov edx, 768
    call barAtX
    mov edx, trim-1000
.endif
barAtX:
    push 0
    push edx
    mov eax, [panels]
    add eax, 8
    push eax
    mov ecx, graphics
    call draw
barDone:
    ret

# Save the image width before drawing. Center only the external
# full-size backgrounds. Smaller sprites retain the coordinates they arrived with.
centerBackdrop:
    mov [0xd3b544], ecx
    cmp dx, width
    jne centered
    cmp cx, 1024
    jne centered
    cmp word ptr [ebx+0x16], 768
    jne centered
    cmp byte ptr [ebx+0x34], 0
    je centered
    mov dword ptr [0xd3b5e0], (width-1024)/2
    mov dword ptr [0xd3b5dc], (height-768)/2
    call clearMatte
centered:
    ret
kingdomFrame:
    cmp word ptr [screenWidth], width
    jne mapTick
    call clearMatte
mapTick:
    jmp 0x4cd810
finish topBar

.ifdef UHD
# Share the two original trim routines. The 800 mode enters at 537100
# with a single strip. In 4K, draw three overlapping strips from below.
begin rightTrim, 0x537100
    push esi
    xor esi, esi
    push esi
    push 760
    mov eax, [panels]
    inc eax
    jmp drawStrip
drawTrim:
    push esi
    mov esi, height-768
nextStrip:
    push esi
    push trim
    mov eax, [panels]
drawStrip:
    add eax, 2
    push eax
    mov ecx, graphics
    call draw
    sub esi, (height-768)/2
    jns nextStrip
    pop esi
    ret
.else
begin rightTrim, 0x537120
trimAtY:
    push eax
    push trim
    mov eax, [panels]
    add eax, 2
    push eax
    mov ecx, graphics
    call draw
    ret
.endif
finish rightTrim

begin backdrop, 0x53e6a4
    call centerBackdrop
    nop
finish backdrop
