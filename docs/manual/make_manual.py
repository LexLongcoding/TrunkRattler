#!/usr/bin/env python3
"""
Builds docs/TrunkRattler-User-Manual.pdf.

Reads the version (CMakeLists.txt) and the factory presets (Source/Presets.h) from the source so the
manual stays in step with the plugin. Screenshots come from docs/images/ (rendered from the real
editor by tests/PluginTests.cpp).

Requires: pip install reportlab pillow
Run from anywhere: python3 docs/manual/make_manual.py
"""
import os, re
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Table, TableStyle,
                                Image, PageBreak, KeepTogether, NextPageTemplate, CondPageBreak)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from PIL import Image as PILImage

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
OUT  = os.path.join(ROOT, "docs", "TrunkRattler-User-Manual.pdf")
IMG  = os.path.join(ROOT, "docs", "images")
SRC  = os.path.join(ROOT, "Source")
FONTS = os.path.join(ROOT, "Resources", "Fonts")
VERSION = re.search(r"project\(TrunkRattler VERSION ([0-9.]+)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)

pdfmetrics.registerFont(TTFont("Tag",  os.path.join(FONTS, "ArchivoBlack-Regular.ttf")))
pdfmetrics.registerFont(TTFont("Hand", os.path.join(FONTS, "SedgwickAve-Regular.ttf")))
pdfmetrics.registerFont(TTFont("Tech", os.path.join(FONTS, "Michroma-Regular.ttf")))
pdfmetrics.registerFont(TTFont("Mono", os.path.join(FONTS, "ShareTechMono-Regular.ttf")))

INK   = colors.HexColor("#15171B")
ICE   = colors.HexColor("#2A8FD6")
ICEHI = colors.HexColor("#5AD1FF")
PINK  = colors.HexColor("#FF2F9A")
AMBER = colors.HexColor("#E08A0C")
SOFT  = colors.HexColor("#EEF3F8")
RULE  = colors.HexColor("#CFD8E2")
MUTED = colors.HexColor("#5F6B78")
PLATE = colors.HexColor("#1D2026")

S = {
    "h1":   ParagraphStyle("h1", fontName="Tag", fontSize=20, leading=26, textColor=INK, spaceAfter=8),
    "h2":   ParagraphStyle("h2", fontName="Tech", fontSize=11.5, leading=16, textColor=ICE, spaceBefore=12, spaceAfter=5),
    "h3":   ParagraphStyle("h3", fontName="Helvetica-Bold", fontSize=10.5, leading=14, textColor=INK, spaceBefore=7, spaceAfter=3),
    "body": ParagraphStyle("body", fontName="Helvetica", fontSize=10, leading=14, textColor=INK, spaceAfter=6),
    "bul":  ParagraphStyle("bul", fontName="Helvetica", fontSize=10, leading=13.8, textColor=INK, leftIndent=14, bulletIndent=3, spaceAfter=2.5),
    "cell": ParagraphStyle("cell", fontName="Helvetica", fontSize=9, leading=12, textColor=INK),
    "cellb": ParagraphStyle("cellb", fontName="Helvetica-Bold", fontSize=9, leading=12, textColor=INK),
    "head": ParagraphStyle("head", fontName="Tech", fontSize=7.5, leading=10, textColor=colors.white),
    "note": ParagraphStyle("note", fontName="Helvetica-Oblique", fontSize=9, leading=12.5, textColor=MUTED, spaceAfter=6),
    "cap":  ParagraphStyle("cap", fontName="Helvetica-Oblique", fontSize=8.5, leading=11, textColor=MUTED, alignment=TA_CENTER, spaceAfter=8),
}

def P(t, st="body"): return Paragraph(t, S[st])
def B(t): return Paragraph(t, S["bul"], bulletText="\u2022")

def table(rows, widths, header=True):
    data = [[Paragraph(c, S["head"] if (header and i == 0) else (S["cellb"] if j == 0 else S["cell"])) for j, c in enumerate(r)]
            for i, r in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    style = [("VALIGN", (0, 0), (-1, -1), "TOP"),
             ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5),
             ("TOPPADDING", (0, 0), (-1, -1), 3.5), ("BOTTOMPADDING", (0, 0), (-1, -1), 3.5),
             ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE)]
    if header:
        style += [("BACKGROUND", (0, 0), (-1, 0), PLATE)]
    for i in range(1 if header else 0, len(rows)):
        if i % 2 == 0: style.append(("BACKGROUND", (0, i), (-1, i), SOFT))
    t.setStyle(TableStyle(style))
    return t

def img(name, width):
    path = os.path.join(IMG, name)
    w, h = PILImage.open(path).size
    return Image(path, width=width, height=width * h / w)

def presets():
    txt = open(os.path.join(SRC, "Presets.h")).read()
    out = []
    for m in re.finditer(r'\{\s*"([^"]+)",\s*"([^"]+)",\s*(\{\}|\{(.*?)\}\s*\})\s*\}', txt, re.S):
        name, desc, body = m.group(1), m.group(2), m.group(4) or ""
        vals = dict((k, float(v)) for k, v in re.findall(r'\{\s*"(\w+)",\s*(-?[0-9.]+)f?\s*\}', body))
        out.append((name, desc, vals))
    return out

DEFAULTS = {"woof": 60, "rattle": 50, "buzz": 35, "clip": 40, "flex": 60, "distance": 30, "trunk_size": 50, "mix": 100, "width": 100, "output": 0}

# ------------------------------------------------------------------ page decoration
def on_cover(c, doc):
    W, H = letter
    c.saveState()
    c.setFillColor(colors.HexColor("#120A26")); c.rect(0, 0, W, H, fill=1, stroke=0)
    c.setFillColor(colors.HexColor("#3A1D1A")); c.rect(0, H * 0.30, W, H * 0.70, fill=1, stroke=0)
    # bricks
    c.setStrokeColor(colors.HexColor("#2A1310")); c.setLineWidth(1.2)
    y = H * 0.30
    row = 0
    while y < H:
        c.line(0, y, W, y)
        off = 22 if row % 2 else 0
        x = off
        while x < W:
            c.line(x, y, x, min(H, y + 15)); x += 44
        y += 15; row += 1
    c.setFillColor(colors.HexColor("#141416")); c.rect(0, 0, W, H * 0.30, fill=1, stroke=0)
    c.restoreState()

def on_page(c, doc):
    W, H = letter
    c.saveState()
    c.setFillColor(PLATE); c.rect(0, H - 0.42 * inch, W, 0.42 * inch, fill=1, stroke=0)
    c.setFont("Tag", 12); c.setFillColor(colors.HexColor("#DDE3EA")); c.drawString(0.6 * inch, H - 0.29 * inch, "TRUNK RATTLER")
    c.setFont("Tech", 7); c.setFillColor(colors.white); c.drawRightString(W - 0.6 * inch, H - 0.27 * inch, "USER MANUAL  -  v" + VERSION)
    c.setFont("Helvetica", 8); c.setFillColor(MUTED); c.drawCentredString(W / 2, 0.45 * inch, str(doc.page))
    c.restoreState()

# ------------------------------------------------------------------ content
def build():
    doc = BaseDocTemplate(OUT, pagesize=letter, title="Trunk Rattler User Manual", author="LexLongcoding",
                          leftMargin=0.75 * inch, rightMargin=0.75 * inch, topMargin=0.8 * inch, bottomMargin=0.75 * inch)
    W, H = letter
    full = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
    doc.addPageTemplates([PageTemplate("cover", [Frame(0.6 * inch, 0.6 * inch, W - 1.2 * inch, H - 1.2 * inch)], onPage=on_cover),
                          PageTemplate("page", [full], onPage=on_page)])
    cw = doc.width
    st = []

    # cover
    st.append(Spacer(1, 0.55 * inch))
    st.append(img("title.png", W - 1.4 * inch))
    st.append(Spacer(1, 0.3 * inch))
    st.append(img("editor.png", W - 1.6 * inch))
    st.append(Spacer(1, 0.3 * inch))
    st.append(Paragraph("USER MANUAL  -  VERSION " + VERSION, ParagraphStyle("c3", fontName="Tech", fontSize=11, leading=16, textColor=colors.white, alignment=TA_CENTER)))
    st.append(Paragraph("VST3  /  AU  /  STANDALONE  -  WINDOWS  /  MACOS  /  LINUX", ParagraphStyle("c4", fontName="Tech", fontSize=8, leading=14, textColor=ICEHI, alignment=TA_CENTER)))
    st.append(NextPageTemplate("page"))
    st.append(PageBreak())

    # 1 intro
    st.append(P("What it is", "h1"))
    st.append(P("Trunk Rattler makes any track sound like it is coming out of a car with an outrageous subwoofer "
                "installation, heard from the outside: deep sub-bass pressure, an amplifier pushed past its limits, "
                "speakers starting to break up, and the whole car reacting to it. Trunk panels boom, the interior trim "
                "chatters, the license plate buzzes on its last bolt."))
    st.append(P("The one design rule behind it: <b>the environment rattles in response to the audio</b>. Every rattle is "
                "driven by the bass itself, cycle by cycle, so it pulses and chatters with the kick and the bass line "
                "instead of sitting on top as a static noise layer. With no bass, nothing rattles."))
    st.append(P("The interface follows the same idea: the sedan on screen squats with the sub, its trunk lid jumps on its "
                "hinges, the plate swings and pressure waves roll out of the trunk, all driven by the same signals as the sound."))
    st.append(P("Install", "h2"))
    st.append(table([
        ["SYSTEM", "WHAT TO DO"],
        ["Windows", "Unzip, then copy <b>Trunk Rattler.vst3</b> to <font name='Mono'>C:\\Program Files\\Common Files\\VST3</font>. "
                    "<b>Trunk Rattler.exe</b> is the standalone app."],
        ["macOS", "Copy <b>Trunk Rattler.vst3</b> to <font name='Mono'>~/Library/Audio/Plug-Ins/VST3</font> and "
                  "<b>Trunk Rattler.component</b> to <font name='Mono'>~/Library/Audio/Plug-Ins/Components</font> (Logic, GarageBand). "
                  "The build is not notarized: if macOS blocks it, run "
                  "<font name='Mono'>xattr -dr com.apple.quarantine</font> on the copied files, or allow it in System Settings, Privacy &amp; Security."],
        ["Linux", "Copy <b>Trunk Rattler.vst3</b> to <font name='Mono'>~/.vst3</font>. The standalone binary runs as is."],
    ], [0.9 * inch, cw - 0.9 * inch]))
    st.append(Spacer(1, 6))
    st.append(P("Then rescan plug-ins in your DAW. Trunk Rattler appears from LexLongcoding as an effect (Distortion category). "
                "It works on stereo or mono tracks; a mono input comes out in stereo."))

    st.append(P("Quick start", "h2"))
    for t in ["Put Trunk Rattler on a bass-heavy track or bus (808s, a bass line, a full beat).",
              "Step through the presets with the 1 to 10 buttons or the &lt;&lt; &gt;&gt; seek buttons. "
              "Click the preset name on the display for a list.",
              "Found a sound you like? Press <b>SAVE</b> and give it a name (see User presets).",
              "Turn <b>WOOF</b> for more weight, <b>RATTLE</b> and <b>BUZZ</b> for more of the car, <b>CLIP</b> to push the amp.",
              "Use <b>DISTANCE</b> to walk away from the car. Use <b>MIX</b> for parallel processing on a full mix.",
              "Watch the IN / OUT meters. The output can never go over -1 dBFS (see Level safety)."]:
        st.append(B(t))

    # 2 panel tour
    st.append(PageBreak())
    st.append(P("The panel", "h1"))
    st.append(img("editor_spl.png", cw * 0.82))
    st.append(P("Preset 10 (SPL COMPETITION) with a beat playing: the plate is swinging, pressure waves leave the trunk, "
                "the PNL and PLT bars on the display are hitting the red.", "cap"))
    st.append(P("The street", "h3"))
    st.append(P("The top half is a parking lot with an ordinary early-2000s four-door sedan. It moves with the audio: the body "
                "squats and shivers with the sub (WOOF), the trunk lid lifts off its latch with the panel rattle (RATTLE, FLEX), "
                "the license plate swings and buzzes (BUZZ), and blue pressure arcs roll out of the trunk with the bass. "
                "The <b>SHAKE</b> button at the right turns the animation off; the sound is not affected."))
    st.append(P("The head unit", "h3"))
    st.append(P("The bottom half is a car-stereo faceplate. The two big illuminated knobs are the main controls: <b>WOOF</b> "
                "(the sub) on the left and <b>CLIP</b> (the amp) on the right. The row below holds the rattle, perspective and "
                "output controls. The LED rings light up to each knob's value, going amber and red near the top."))
    st.append(KeepTogether(table([
        ["KNOB GESTURE", "RESULT"],
        ["Drag up / down (or left / right)", "Change the value"],
        ["Shift + drag", "Fine adjustment"],
        ["Double-click", "Back to the default"],
        ["Hover", "Short description of the control"],
    ], [2.4 * inch, cw - 2.4 * inch])))
    st.append(CondPageBreak(2.2 * inch))
    st.append(P("The display", "h3"))
    st.append(P("The vacuum-fluorescent display shows the preset number and name. While you turn a knob it shows that control "
                "and its value instead, then goes back to the preset name. Under the name:"))
    for t in ["<b>SUB / LIMIT / PEAK</b> indicators: SUB lights when the subwoofer is moving, LIMIT when the safety limiter is "
              "working, PEAK when the output is within 1.5 dB of the ceiling.",
              "<b>IN</b> and <b>OUT</b> peak meters, -48 to 0 dBFS, and the limiter's gain reduction.",
              "Four bars on the right: <b>SUB</b> (sub excursion), <b>PNL</b> (panels and trim rattling), "
              "<b>PLT</b> (license plate and metal buzz) and <b>OUT</b> (output level)."]:
        st.append(B(t))
    st.append(img("editor_touch.png", cw * 0.55))
    st.append(P("Turning WOOF: the display shows the control and its value.", "cap"))

    # 3 controls
    st.append(PageBreak())
    st.append(P("Controls", "h1"))
    st.append(table([
        ["CONTROL", "RANGE", "DEF.", "WHAT IT DOES"],
        ["WOOF", "0-100 %", "60 %", "Subwoofer intensity. Boosts the mono sub band (up to +15 dB) and the trunk's port resonance, and "
                                   "saturates it for pressure and harmonics you can hear on small speakers. It also drives everything that rattles."],
        ["CLIP", "0-100 %", "40 %", "Amplifier overload. Adds a pumping compressor, up to 22 dB of drive into asymmetric amp clipping "
                                   "and the rails, and voice-coil rub when the cone runs out of travel (the blown-speaker sound)."],
        ["RATTLE", "0-100 %", "50 %", "Panel vibration and loose objects: how easily the trunk panels, interior trim and loose stuff "
                                     "start to move, and how loud they are."],
        ["BUZZ", "0-100 %", "35 %", "Metallic sympathetic resonance: the license plate, grille and a gritty buzz that follows the sub cone."],
        ["FLEX", "0-100 %", "60 %", "How much the rattles react to the signal. Low: a smoother rattle that follows the overall bass level. "
                                   "High: every single bass cycle slaps the panels, and their pitch rises as they are pushed harder."],
        ["TRUNK SIZE", "0-100 %", "50 %", "The enclosure: from a tiny COUPE (higher, tighter, boxier) through COMPACT and SEDAN to FULL SIZE "
                                         "(lower crossover, deeper port resonance, lower panel modes)."],
        ["DISTANCE", "0-100 %", "30 %", "Perspective: from right beside the car to down the street. Even close up you are outside the car, "
                                       "so the body already filters out the top end; further away the music gets duller still, "
                                       "a ground reflection appears and the stereo image narrows. "
                                       "The bass and the rattles on the outside of the car carry further than the music."],
        ["MIX", "0-100 %", "100 %", "Dry / wet. Lower it for parallel processing on a bus or full mix."],
        ["WIDTH", "0-200 %", "100 %", "Stereo image of the processed sound (0 % = mono, 200 % = extra wide). The sub is always mono."],
        ["OUTPUT", "-24 to +12 dB", "0 dB", "Output trim, before the safety limiter."],
    ], [0.95 * inch, 0.8 * inch, 0.72 * inch, cw - 2.47 * inch]))

    st.append(PageBreak())
    st.append(P("How it works", "h1"))
    st.append(P("Signal flow, matching the sections printed on the faceplate:"))
    st.append(table([
        ["STAGE", "WHAT HAPPENS"],
        ["INPUT AUDIO", "The original source, stereo or mono."],
        ["SUB PRESSURE", "Low-pass crossover (80-125 Hz, set by TRUNK SIZE) on the mono sum, infrasonic high-pass, trunk/port resonance (45-70 Hz), sub boost and saturation (WOOF)."],
        ["AMP", "Music plus sub into a pumping compressor, drive, asymmetric clipping, rail clipping and voice-coil rub (CLIP)."],
        ["TRUNK RATTLE", "A low-frequency envelope follower and the sub waveform itself open a gate each time the panels lift off; the gate excites banks of tuned resonators and noise (RATTLE, FLEX)."],
        ["CABIN VIBRATION", "A metallic buzz that follows the cone, and stiff, high-Q license-plate modes struck by each panel slap (BUZZ)."],
        ["DISTANCE", "Steep car-body low-pass (24 dB/octave, about 4 kHz close up down to 600 Hz far away), ground reflection and image narrowing (DISTANCE)."],
        ["OUTPUT MIXER", "Dry/wet, stereo width, loudness compensation, output trim, then the safety stage."],
    ], [1.25 * inch, cw - 1.25 * inch]))
    st.append(P("The rattle sources", "h3"))
    st.append(table([
        ["REGION", "SIMULATED SOURCE", "CONTROLLED BY"],
        ["45-70 Hz", "Trunk panels and large body cavities: a boom that swells with the sub", "RATTLE, TRUNK SIZE"],
        ["80-120 Hz", "License plate and loose metal hardware flapping on their bolts", "BUZZ"],
        ["150-250 Hz", "Interior plastic trim and smaller panels (plus a few smaller pieces higher up)", "RATTLE, TRUNK SIZE"],
        ["0.5-2.5 kHz", "Metallic plate ring and the buzzing contact that follows the cone", "BUZZ"],
        ["1.5-2 kHz", "Speaker grille and fine mechanical chatter", "RATTLE + BUZZ"],
    ], [0.95 * inch, cw - 2.35 * inch, 1.4 * inch]))
    st.append(P("Left and right use slightly different panels, so the rattle has a natural width.", "note"))

    # 4 presets
    st.append(PageBreak())
    st.append(P("Presets", "h1"))
    st.append(P("Ten factory presets, on the 1 to 10 buttons. Each one starts from the defaults; the table lists the settings that differ. "
                "Your DAW saves whatever you change with the project, and you can save your own presets too."))
    keymap = [("woof", "WOOF"), ("rattle", "RATTLE"), ("buzz", "BUZZ"), ("clip", "CLIP"), ("flex", "FLEX"),
              ("distance", "DIST"), ("trunk_size", "SIZE"), ("mix", "MIX"), ("width", "WIDTH"), ("output", "OUT")]
    rows = [["#", "PRESET", "CHARACTER", "SETTINGS"]]
    for i, (name, desc, vals) in enumerate(presets()):
        settings = ", ".join("%s %g%s" % (lab, vals[k], " dB" if k == "output" else "") for k, lab in keymap if k in vals and vals[k] != DEFAULTS[k])
        rows.append([str(i + 1), "<b>%s</b>" % name, desc, settings or "defaults"])
    t = table(rows, [0.3 * inch, 1.45 * inch, 2.75 * inch, cw - 4.5 * inch])
    st.append(t)

    st.append(P("User presets", "h2"))
    for t in ["Press <b>SAVE</b> (right of the preset buttons), type a name and press Save. Saving with the name of an "
              "existing user preset replaces it.",
              "Click the preset name on the display to open the preset list: factory presets first, then your "
              "<b>USER</b> presets. The menu can also save, delete the loaded user preset, or show the presets folder.",
              "While a user preset is loaded the display shows <b>USR</b> and its name. Its name is saved with your project.",
              "Each preset is a small text file (.trpreset) you can copy to another computer or share. The folder is "
              "<font name='Mono'>%APPDATA%\\LexLongcoding\\Trunk Rattler\\Presets</font> on Windows, "
              "<font name='Mono'>~/Library/LexLongcoding/Trunk Rattler/Presets</font> on macOS and "
              "<font name='Mono'>~/.config/LexLongcoding/Trunk Rattler/Presets</font> on Linux."]:
        st.append(B(t))

    st.append(P("Level safety", "h2"))
    st.append(P("Trunk Rattler is built to sound violently overloaded without producing unsafe levels:"))
    for t in ["A <b>look-ahead peak limiter</b> (1.5 ms) with a hard ceiling keeps every output sample at or below -1 dBFS, "
              "whatever the settings, the OUTPUT trim or the input level. Its look-ahead is reported to the DAW as latency, "
              "so delay compensation keeps everything in time.",
              "<b>Loudness compensation</b>: turning WOOF, CLIP, RATTLE and BUZZ up does not simply make the track louder, so you can "
              "judge the character by ear. The factory presets land within a few dB of the input level.",
              "An <b>infrasonic filter</b> on the sub and a DC / 18 Hz filter on the output keep useless very-low energy out of your speakers."]:
        st.append(B(t))
    st.append(P("Using it on a full mix", "h3"))
    for t in ["Start with SUBTLE THUMP (preset 8): MIX 50 %, WOOF 35 %, very little rattle.",
              "Keep WOOF under about 50 % on a full mix: the sub band is mono and adds up quickly with the existing bass.",
              "Lower MIX rather than WOOF if you want the rattle but less low end.",
              "If the LIMIT indicator is lit all the time, lower OUTPUT by a few dB so the limiter is not doing the work."]:
        st.append(B(t))

    st.append(CondPageBreak(2.5 * inch))
    st.append(P("Performance", "h2"))
    st.append(P("The DSP is light: a few dozen filters per channel, no oversampling and no FFTs. "
                "The car animation is made from pre-rendered images that are only moved and tilted each frame, and nothing is "
                "redrawn when the car is still. The window lowers its own frame rate if the computer is busy. If you still want "
                "the lightest possible window, switch <b>SHAKE</b> off; the setting is saved with your project."))
    st.append(P("Troubleshooting", "h2"))
    st.append(table([
        ["PROBLEM", "TRY THIS"],
        ["No rattle at all", "The rattles are driven by bass. Feed it something with low end, raise WOOF and RATTLE, or lower TRUNK SIZE."],
        ["Too much low end on a mix", "Lower WOOF, or MIX. Try preset 8."],
        ["Sounds dull", "That is the car body: from outside a car you hear almost no top end. Lower DISTANCE, or lower MIX to blend the original highs back in."],
        ["Plugin not found (macOS)", "Remove the quarantine flag (see Install) and rescan. Logic uses the .component (AU)."],
        ["Window too big or small", "Drag the bottom-right corner. The window scales from 60 % to 200 %."],
    ], [1.75 * inch, cw - 1.75 * inch]))

    st.append(P("Credits and license", "h2"))
    st.append(P("Trunk Rattler by LexLongcoding. Free and open source under the GNU AGPL v3: "
                "github.com/LexLongcoding/TrunkRattler. Built with JUCE. Fonts: Archivo Black (Omnibus-Type), Sedgwick Ave "
                "(Kevin Burke, Luke Swart), Michroma (Vernon Adams), Share Tech Mono (Carrois Apostrophe), all under the SIL Open Font License 1.1. "
                "The car is an original drawing of a generic sedan, not any particular model. VST is a trademark of Steinberg Media Technologies GmbH."))
    doc.build(st)
    print("wrote", OUT)

if __name__ == "__main__":
    build()
