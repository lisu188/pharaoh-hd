"""Game inputs and addresses for the isolated x86 gameplay tests."""

IMAGE = 0x400000
INPUTS = {
    "Pharaoh.exe": (2142208, "b21b7d719491bb45dfb324ba95231a5b0960ab25fea1bf3fb21da65da7eca662"),
    "Pharaoh_Text.eng": (
        269804,
        "d1476f51aaeddb2f91e6ec1f71628b6d5734318f9393e32275fad63e8c26958e",
    ),
    "Pharaoh_Model_Normal.txt": (
        26799,
        "00f593bd1639344f11e94279a9773aada24f0bbfea9a48c870db13d029deeaba",
    ),
    "Tax_Sentiment_Model_Normal.txt": (
        1139,
        "9b05f6fd4f15aa88366fe846ab81ac1cde479a4c81d2a2342a46f2f26da5486d",
    ),
}


def tables(work):
    """Use the English Normal house and tax tables, retaining the integer fields needed here."""
    tax = [
        line.split("{,")[1].split(",}")[0].split(",")
        for line in (work / "Tax_Sentiment_Model_Normal.txt")
        .read_text(encoding="latin1")
        .splitlines()
        if "{," in line
    ]
    houses = [
        line.split("{,")[1].split(",")[:22]
        for line in (work / "Pharaoh_Model_Normal.txt").read_text(encoding="latin1").splitlines()
        if line.startswith("House ") and "{," in line
    ]
    if (
        len(tax) != 26
        or len(houses) != 20
        or any(len(r) != 11 for r in tax)
        or any(len(r) != 22 for r in houses)
    ):
        raise ValueError("Unexpected game tables")
    with (work / "models.h").open("w") as out:
        for name, rows in [("tax", tax), ("house", houses)]:
            data = ",".join(str(int(v)) for row in rows for v in row)
            print("static const int " + name + "[]={" + data + "};", file=out)


def sections(suite):
    # Each tuple specifies a half-open VA interval. Only these bytes come from the EXE.
    # Test glue at other addresses handles entry/return, presentation and external services.
    ranges = []
    glue = {}
    if suite in ("city", "finance"):
        ranges.extend(
            [(0x4CC110, 0x4CC15D), (0x4CDE60, 0x4CDE7C), (0x4C38F0, 0x4C3943), (0x5D1974, 0x5D19B0)]
        )
    if suite in ("city", "advice"):
        ranges.append((0x538050, 0x538850))
        glue[0x4D6160] = glue[0x4D6200] = "jmp draw"
        for va in (0x4CF090, 0x536820, 0x4D6250, 0x425730):
            glue[va] = "ret"
    if suite == "advice":
        ranges.extend(
            [
                (0x40D130, 0x40D199),  # Chief Overseer click handler
                (0x4E9500, 0x4E967D),  # sentiment to migration cause
                (0x52C879, 0x52C98D),  # migration row
                (0x52CE6E, 0x52CF95),  # religion row
            ]
        )
        # Enter each summary row with the preceding draw call's stack depth.
        glue[0x52C874] = "push %edi; push %esi; push %ebx; xor %ebx,%ebx"
        glue[0x52C98D] = "add $36,%esp; pop %ebx; pop %esi; pop %edi; ret"
        glue[0x52CE65] = "push %ebp; push %ebx; push %esi; push %edi; xor %ebp,%ebp; sub $72,%esp"
        glue[0x52CF95] = "add $36,%esp; pop %edi; pop %esi; pop %ebx; pop %ebp; ret"
    if suite == "city":
        ranges.extend(
            [
                (0x458F80, 0x45901E),
                (0x4E8840, 0x4E8DAB),
                (0x4E8EC0, 0x4E8F78),
                (0x52C713, 0x52C879),
            ]
        )
        # Supply the stack effect of the heading preceding this section of the panel.
        glue[0x52C70C] = "push %ebx; push %esi; xor %ebx,%ebx; sub $0x24,%esp"
        glue[0x52C879] = "pop %esi; pop %ebx; ret"
        glue[0x4E2970] = "jmp notice"
    if suite == "finance":
        ranges.extend(
            [
                (0x40A179, 0x40A197),
                (0x45247F, 0x4524AC),
                (0x451B10, 0x451BBE),
                (0x459D20, 0x459EB2),
                (0x45A450, 0x45AA2E),
                (0x46E1E0, 0x46E7B5),
                (0x46E880, 0x46EDC3),
                (0x4CDE40, 0x4CDE5D),
                (0x4E9680, 0x4E96C0),
            ]
        )
        glue[0x40A197] = glue[0x4524AC] = "ret"
        # Three transaction fragments. Supply the city offset and their normal input registers.
        ranges.extend(
            [(0x4929B8, 0x492A07), (0x44C2D9, 0x44C2F7), (0x45536B, 0x4553EF), (0x40AB9D, 0x40AC0D)]
        )
        glue[0x4929AC] = "push %esi; push %ebx; push %ebp; mov 16(%esp),%esi; mov $1,%ebx"
        glue[0x492A07] = "pop %ebp; pop %ebx; pop %esi; ret"
        glue[0x44C2CE] = "push %ebx; push %ebp; mov 12(%esp),%ebx; mov $0x49d8,%eax"
        glue[0x44C2F7] = "ret"
        glue[0x455366] = "mov $0x49d8,%ecx"
        glue[0x4553EF] = "ret"
        glue[0x40AB97] = "push %edi; mov $0x49d8,%eax"
        glue[0x40AC0D] = "pop %edi; ret"
    if suite in ("age", "win"):
        ranges.extend(
            [
                (0x4583F0, 0x458531),
                (0x458540, 0x458873),
                (0x4E8F80, 0x4E90E3),
                (0x458E20, 0x45901E),
                (0x458880, 0x45894A),
                (0x4CDE40, 0x4CDE7C),
                (0x4E8610, 0x4E8837),
                (0x4E92C0, 0x4E9495),
                (0x5E49AC, 0x5E4B8C),
            ]
        )
        glue[0x4E0CF0] = "ret"  # Population milestone notifications
    if suite == "win":
        ranges.extend(
            [
                (0x409020, 0x40904F),
                (0x409080, 0x4090AF),
                (0x4090E0, 0x4090FA),
                (0x4DE9C8, 0x4DEA06),
                (0x4EA280, 0x4EA731),
                (0x4EA920, 0x4EA92B),  # time-limit transition
                (0x41AA20, 0x41AA58),
            ]
        )
        glue[0x4DEA06] = glue[0x51F780] = "ret"
        glue[0x4E0CF0] = "jmp event"
        # The time-limit-only control calls a file check and the UI clock.
        glue[0x4183D0] = "xor %eax,%eax; ret"
        glue[0x56F22C] = ".long fake_clock"
        glue[0x56F230] = "fake_clock: xor %eax,%eax; ret"
    if suite == "orders":
        ranges.extend(
            [
                (0x406300, 0x406460),
                (0x40F860, 0x40F992),
                (0x4525F0, 0x4528A2),
                (0x46A260, 0x46A319),  # shipwright record allocation and release
                (0x46EFB0, 0x46F02B),  # ferry terminal record allocation
                (0x46AC10, 0x46B471),
                (0x46FEF0, 0x47090A),
                (0x474380, 0x474F50),
                (0x470990, 0x4709EC),
                (0x470EB6, 0x470EEB),
                (0x4723BB, 0x4723E5),
                (0x4724F4, 0x472783),
                (0x47BF50, 0x47C13E),
                (0x5CC8C0, 0x5CC9E0),
                (0x485080, 0x4851AE),
                (0x485830, 0x485888),
                (0x4A4340, 0x4A43EB),  # enter and leave a shipwright queue
                (0x4F68F0, 0x4F6A4D),  # queue operations with preallocated storage
                (0x5596D0, 0x55981D),
            ]
        )
        # No tile drawing, audio, map refreshes or unrelated production in this fixture.
        for va in [
            0x4767D0,
            0x477500,
            0x4776F0,
            0x4777C0,
            0x47BAE0,
            0x47B480,
            0x477890,
            0x476530,
            0x475720,
            0x47AFD0,
            0x475CC0,
            0x47BD50,
            0x47B590,
            0x5178B0,
            0x517370,
            0x517660,
            0x5178E0,
            0x53B090,
            0x47C480,
        ]:
            glue[va] = "ret"
        for va in [0x443B90, 0x4439C0, 0x559480]:
            glue[va] = "xor %eax,%eax; ret"
    if suite == "display":
        ranges.extend(
            [
                (0x407620, 0x407695),
                (0x407870, 0x4078EE),
                (0x4D9B20, 0x4D9B60),
                (0x4DA346, 0x4DA390),
                (0x4DA7F5, 0x4DA83F),
                (0x4DABDA, 0x4DAC24),
                (0x4DB0A5, 0x4DB0F7),
                (0x4DB5F1, 0x4DB647),
                (0x4DBB5E, 0x4DBBC0),
                (0x426CCA, 0x426D4C),  # DirectDraw mode selection and fallback
                (0x425330, 0x42542B),  # top menu buttons
                (0x4CBF30, 0x4CBFF3),
                (0x4CC5C0, 0x4CCE81),
                (0x4D5D70, 0x4D5D82),
                (0x4D5FE0, 0x4D6042),
                (0x4D6090, 0x4D6153),
                (0x4D6250, 0x4D637D),
                (0x4D6860, 0x4D68F2),
                (0x57C048, 0x57C05A),
                (0x5C91F0, 0x5C9270),
                (0x5E047C, 0x5E059C),
                (0x406250, 0x4062C9),  # status hit testing
                (0x40C810, 0x40C889),  # confirm the dialog or copy the name into the field
                (0x40CAC6, 0x40CB2B),  # editor monument picker
                (0x40CBE0, 0x40CC38),  # editor monument era picker
                (0x4261D0, 0x4264C4),  # button dispatch and hover hit test
                (0x4D81A3, 0x4D8214),  # Egyptian name mouse origin through click dispatch
                (0x520D00, 0x520D9C),  # name panel through its first label
                (0x5C4358, 0x5C480C),  # 42 rows and OK button
                (0x40FA40, 0x412500),  # original pixel and sprite drawing
                (0x425730, 0x42583F),  # original button drawing
                (0x427A20, 0x42C736),  # clipped and unclipped terrain diamonds
                (0x43E670, 0x43EF07),  # minimap and viewport rectangle
                (0x442800, 0x44286A),  # Kingdom map panning limits
                (0x4303A0, 0x430480),  # city clip rectangle and grid dimensions
                (0x430790, 0x43095C),  # city mouse-to-tile mapping
                (0x430D30, 0x430E57),  # camera position and clip setup
                (0x430EF0, 0x4316F0),  # city terrain loop
                (0x47A1C0, 0x47A1EB),  # terrain edge test
                (0x4DDDC0, 0x4DDDDD),  # draw current view
                (0x53B670, 0x53B686),  # terrain counters
                (0x4CC110, 0x4CC15D),  # lookup of the in-memory display option
                (0x4CD3E0, 0x4CDC6D),  # fills and clipping
                (0x4CDF20, 0x4CDF67),  # external 555 colour handling
                (0x4CF988, 0x4CFA92),  # startup until the first desktop query
                (0x4CFD60, 0x4CFE50),  # settings change until the first window API
                (0x4DDEC0, 0x4DDF6D),  # expanded and collapsed map setup
                (0x51E930, 0x51F093),  # layout, vertical border and panels
                (0x51F0A0, 0x51F777),  # menu background and status coordinates
                (0x51FDDD, 0x51FFCD),  # intermediate sidebar frames
                (0x5F8260, 0x5F8320),  # stock movement curve
                (0x52F8B0, 0x52F991),  # Kingdom map through pixel draw and clip setup
                (0x536670, 0x536710),
                (0x537100, 0x53713B),
                (0x53E590, 0x53F243),
                (0x53F4A0, 0x53F4EA),  # minimap sprites
                (0x5C7300, 0x5C79C8),  # button rows
                (0x53F790, 0x53F7C4),  # external image cache
                (0x5D2A10, 0x5D2A24),  # Kingdom map size and borders
            ]
        )
        # Record the original UI calls and leave before opening the next screen.
        glue[0x403C00] = "jmp monument_picker"
        # Enter the monument picker after the editor has counted the choices.
        glue[0x40CABF] = "push %esi; push %ebx; mov $8,%ebx"
        glue[0x40CB2B] = "pop %ebx; pop %esi; ret"
        glue[0x4D81A1] = "push %esi; push %edi"
        glue[0x4D8214] = "pop %edi; pop %esi; ret"
        # Pass through the hovered row without drawing its highlight. The original
        # click handler still selects the name, looks up the string and copies it.
        glue[0x4D6740] = "mov 20(%esp),%eax; ret"
        for va in (0x4CC500, 0x4CC3C0, 0x4CC3E0):
            glue[va] = "ret"  # omit the text editor refresh
        glue[0x536820] = "jmp name_panel"
        glue[0x4D6200] = "jmp name_label"
        glue[0x520D9C] = "add $36,%esp; pop %edi; pop %esi; ret"
        # Observe return at success or failure, before the next OS call.
        glue[0x426D4C] = "xor %eax,%eax; ret"
        glue[0x426D65] = "mov $1,%eax; ret"
        glue[0x414BD0] = "jmp 0x51e930"
        glue[0x4E2AB0] = "ret"
        # Match the saved registers and stack at the two display setup boundaries.
        glue[0x4CF982] = "push %ebp; push %ebx; push %esi; push %edi; push %eax; push %eax"
        glue[0x4CFA92] = "add $4,%esp; pop %edi; pop %esi; pop %ebx; pop %ebp; ret"
        glue[0x4CFE50] = "add $20,%esp; pop %esi; add $16,%esp; ret"
        # Test the original Kingdom input predicates just up to dispatch.
        # Save the registers normally preserved by their outer event handler.
        glue[0x407000] = (
            "push %ebx; push %ebp; push %esi; push %edi; mov 20(%esp),%eax; "
            "mov 0xe38e34,%ecx; xor %esi,%esi; call *%eax; "
            "pop %edi; pop %esi; pop %ebp; pop %ebx; ret"
        )
        unwind = "pop %edi; pop %esi; pop %ebp; pop %ebx; pop %ecx; ret"
        glue[0x407695] = "mov $1,%eax; " + unwind
        glue[0x40785F] = "xor %eax,%eax; " + unwind
        glue[0x4078EE] = "mov $1,%eax; pop %edi; pop %esi; pop %ebx; add $20,%esp; ret"
        for va in (0x4D9B60, 0x4DA390, 0x4DA83F, 0x4DAC24, 0x4DB34D, 0x4DB647, 0x4DBBC0):
            glue[va] = "mov $1,%eax; ret"
        for va in (0x4D9B79, 0x4DB01E, 0x4DABA1, 0x4DB0F7, 0x4DD8C3, 0x4DB899, 0x4DBE0C):
            glue[va] = "xor %eax,%eax; ret"
        glue[0x52F991] = "pop %edi; pop %esi; pop %ebp; pop %ebx; add $20,%esp; ret"
        # Supply only the external sprite bytes. Execute the real clipping and draws.
        glue[0x4CE310] = "ret"
        glue[0x4CE480] = "jmp read_pixels"
        # Omit editor tool logic, notifications and non-terrain city layers.
        for va in (0x425900, 0x533E70, 0x436B60, 0x51F780, 0x43B630, 0x439740, 0x43E300):
            glue[va] = "ret"
    return ranges, glue
