from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from pathlib import Path
from datetime import date

ROOT=Path(__file__).resolve().parent.parent
out=ROOT/'Q20_Game_Boy_Port_Writeup.docx'
doc=Document()
sec=doc.sections[0]
sec.top_margin=Inches(.72);sec.bottom_margin=Inches(.68);sec.left_margin=Inches(.8);sec.right_margin=Inches(.8)
styles=doc.styles
for name in ['Normal','Title','Heading 1','Heading 2','Heading 3']:
    styles[name].font.name='Times New Roman'
    styles[name]._element.rPr.rFonts.set(qn('w:eastAsia'),'Times New Roman')
styles['Normal'].font.size=Pt(10.5);styles['Normal'].paragraph_format.line_spacing=1.07;styles['Normal'].paragraph_format.space_after=Pt(5);styles['Normal'].paragraph_format.keep_together=True
styles['Title'].font.size=Pt(24);styles['Title'].font.bold=True;styles['Title'].font.color.rgb=RGBColor(0x1B,0x2E,0x47)
styles['Heading 1'].paragraph_format.keep_with_next=True;styles['Heading 1'].paragraph_format.keep_together=True
styles['Heading 2'].paragraph_format.keep_with_next=True;styles['Heading 2'].paragraph_format.keep_together=True
styles['Heading 1'].font.size=Pt(16);styles['Heading 1'].font.bold=True;styles['Heading 1'].font.color.rgb=RGBColor(0x1B,0x2E,0x47);styles['Heading 1'].paragraph_format.space_before=Pt(14);styles['Heading 1'].paragraph_format.space_after=Pt(5)
styles['Heading 2'].font.size=Pt(12.5);styles['Heading 2'].font.bold=True;styles['Heading 2'].font.color.rgb=RGBColor(0x2C,0x52,0x70);styles['Heading 2'].paragraph_format.space_before=Pt(8);styles['Heading 2'].paragraph_format.space_after=Pt(3)
styles['Heading 3'].font.size=Pt(11)
# header/footer
header=sec.header.paragraphs[0];header.alignment=WD_ALIGN_PARAGRAPH.RIGHT
r=header.add_run('20Q FOR GAME BOY  |  TECHNICAL WRITE-UP');r.font.name='Times New Roman';r.font.size=Pt(8);r.font.color.rgb=RGBColor(100,110,120)
footer=sec.footer.paragraphs[0];footer.alignment=WD_ALIGN_PARAGRAPH.CENTER
footer.add_run('Tyler Hartman  •  Build dated December 1, 2026  •  ')
fld=OxmlElement('w:fldSimple');fld.set(qn('w:instr'),'PAGE');footer._p.append(fld)

def p(text='',style=None,boldlead=None):
    para=doc.add_paragraph(style=style)
    if boldlead and text.startswith(boldlead):
        para.add_run(boldlead).bold=True;para.add_run(text[len(boldlead):])
    else:para.add_run(text)
    return para
def bullet(label,text):
    para=doc.add_paragraph(style='List Bullet')
    para.add_run(label).bold=True;para.add_run(text);return para
def table(headers,rows,widths=None):
    t=doc.add_table(rows=1,cols=len(headers));t.alignment=WD_TABLE_ALIGNMENT.CENTER;t.style='Table Grid'
    for i,h in enumerate(headers):
        c=t.rows[0].cells[i];c.text=h;shade(c,'1B2E47')
        for rr in c.paragraphs[0].runs:rr.bold=True;rr.font.color.rgb=RGBColor(255,255,255)
    for row in rows:
        cells=t.add_row().cells
        for i,value in enumerate(row):
            cells[i].text=str(value);cells[i].vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER
    for row in t.rows:
        for c in row.cells:
            for pp in c.paragraphs:
                pp.paragraph_format.space_after=Pt(2);pp.paragraph_format.space_before=Pt(1)
                for rr in pp.runs:rr.font.name='Times New Roman';rr.font.size=Pt(9)
    if widths:
        for row in t.rows:
            for i,w in enumerate(widths):row.cells[i].width=Inches(w)
    doc.add_paragraph().paragraph_format.space_after=Pt(1)
    return t
def shade(cell,fill):
    tcPr=cell._tc.get_or_add_tcPr();shd=OxmlElement('w:shd');shd.set(qn('w:fill'),fill);tcPr.append(shd)
def link(paragraph,text,url):
    part=paragraph.part;rid=part.relate_to(url,'http://schemas.openxmlformats.org/officeDocument/2006/relationships/hyperlink',is_external=True)
    h=OxmlElement('w:hyperlink');h.set(qn('r:id'),rid);r=OxmlElement('w:r');pr=OxmlElement('w:rPr')
    color=OxmlElement('w:color');color.set(qn('w:val'),'0563C1');pr.append(color)
    u=OxmlElement('w:u');u.set(qn('w:val'),'single');pr.append(u)
    r.append(pr);tx=OxmlElement('w:t');tx.text=text;r.append(tx);h.append(r);paragraph._p.append(h)

# Cover
para=doc.add_paragraph();para.paragraph_format.space_before=Pt(70)
para.alignment=WD_ALIGN_PARAGRAPH.CENTER
rr=para.add_run('20Q');rr.bold=True;rr.font.name='Times New Roman';rr.font.size=Pt(38);rr.font.color.rgb=RGBColor(27,46,71)
para=doc.add_paragraph(style='Title');para.alignment=WD_ALIGN_PARAGRAPH.CENTER;para.add_run('The Complete Game Boy Port')
para=doc.add_paragraph();para.alignment=WD_ALIGN_PARAGRAPH.CENTER
rr=para.add_run('A technical and player’s guide to the full 20Q brain on DMG hardware');rr.italic=True;rr.font.size=Pt(13)
for _ in range(2):doc.add_paragraph()
para=doc.add_paragraph();para.alignment=WD_ALIGN_PARAGRAPH.CENTER
para.add_run('By Tyler Hartman').bold=True
para=doc.add_paragraph();para.alignment=WD_ALIGN_PARAGRAPH.CENTER;para.add_run('ROM build date: December 1, 2026')
para=doc.add_paragraph();para.alignment=WD_ALIGN_PARAGRAPH.CENTER;para.paragraph_format.space_before=Pt(70)
para.add_run('A full-database, button-driven port with lifetime records, replay tools, live rankings, Look Ahead, and a four-shade brain map.').font.size=Pt(12)
doc.add_page_break()

doc.add_heading('At a glance',1)
p('20Q for Game Boy carries the supplied web game’s complete target/question data onto original monochrome Game Boy hardware. It contains 3,083 target entries, 365 questions, and all 12 answer responses. The ROM uses the same packed answer flags and scoring model as the JavaScript engine, then presents the game through the Game Boy’s buttons, tile display, cartridge ROM banking, and battery-backed save RAM.')
table(['Item','Port detail'],[
('Platform','Original DMG-compatible Game Boy ROM; also intended for compatible emulators and Analogue Pocket.'),
('ROM image','1 MiB, MBC5 mapper, 64 × 16 KiB bank layout.'),
('Save memory','32 KiB cartridge RAM; lifetime 20Q Wins and Player Wins persist in the emulator’s cartridge save.'),
('Game content','3,083 targets, 365 questions, 12 answer types, plus Right/Wrong/Close guess feedback.'),
('Rules','First guess after 20 answers; bonus questions can continue up to 30.'),
('Build','Version 1, December 1, 2026.'),
('Author','Tyler Hartman, Game Boy port and write-up.'),
('JavaScript source credit','Jordan Scales, creator of the 20q.jordanscales.com web implementation.'),
])
p('This write-up describes the delivered source and ROM. The runtime implementation is a C reimplementation of the supplied JavaScript engine’s scoring and question selection. It is not JavaScript executing on the Game Boy.')

doc.add_heading('Project and credits',1)
p('The project began with the question of whether the full web-based 20Q experience could be brought to a DMG Game Boy. The completed port retains the large source database and makes the decision process visible through the kinds of stats and inspection screens that make the web version fun to explore.')
p('Game Boy port, cartridge build, and documentation: Tyler Hartman. Original 20Q AI game and engine: Robin Burgener, whose work began in 1988.')
para=doc.add_paragraph();para.add_run('The JavaScript web game is by Jordan Scales. He introduced it with the project title ')
link(para,'“I distilled the brain of the 20Q handheld game into a website”','https://news.ycombinator.com/item?id=50600941')
para.add_run('. The original 20Q AI game was created by Robin Burgener, whose work began in 1988.')
p('The port uses the source project’s supplied database and layout data. The exact license notice and redistribution terms should be checked in the upstream project before republishing source assets separately.')

doc.add_heading('What the player gets',1)
bullet('A complete question-and-guess loop. ','The machine asks from the source set, takes the selected response, updates candidate scores, and either asks another question or makes a guess.')
bullet('Visible statistics. ','The title screen shows lifetime 20Q Wins and Player Wins. During play, the Brain menu offers current ranking, in-play count, score changes, question split counts, and target-level inspection.')
bullet('Round review. ','The timeline can step backward and forward through questions and guesses. A web replay code can be entered so a round can be shared between the browser implementation and the Game Boy port.')
bullet('Interactive exploration. ','Look Ahead previews response branches, the question shortlist compares the six best candidate questions, the catalog searches targets, and the map displays all objects in the source layout.')
bullet('Random and deterministic presets. ','The title screen toggles between Random and Deterministic, defaulting to Random. In Random mode, A Play selects an opening question using Game Boy timing registers. START Self-Play also selects a target from the database. Deterministic mode uses the standard opening question and repeats the same target in self-play. 20Q answers using the target’s stored responses. Self-play does not change lifetime records, and B stops it.')
bullet('DMG presentation. ','The interface uses the original Game Boy’s four grayscale shades. The split map gives the four answer-flag combinations separate shades and a labeled key.')

doc.add_heading('Controls and screen flow',1)
table(['Where','Input','Action'],[
('Title','A','Start a new round using the selected preset. Random is the default and chooses a timing-register-based opening question.'),
('Title','Select','Toggle the Random / Deterministic gameplay preset.'),
('Title','START','Start self-play with the selected preset.'),
('Title','B','Open the single-screen credits.'),
('Credits','A / B','Return to the title screen.'),
('Question / guess','Up and Down','Move through the visible response list.'),
('Question','Left and Right','Switch between the two columns of six answers. All 12 are on screen together.'),
('Question / guess','A','Submit the highlighted answer or guess result.'),
('Question / guess','B','Undo the previous event when the round history allows it.'),
('During a round','Select','Open the Brain menu.'),
('Brain menu','A','Open the selected analysis screen.'),
('Brain menu','A on Randomize question','Choose a new unanswered question at random and return to play.'),
('Brain menu','B','Return to the round.'),
('Game over','Select','Inspect the completed round and its history.'),
('Game over','A / B','Start another round / return to title.'),
])
p('The 12 answer responses are Yes, No, Unknown, Probably, Doubtful, Sometimes, Rarely, Usually, Depends, Irrelevant, Partly, and Maybe. When 20Q is making a guess, the available feedback is Right, Wrong, or Close.')

doc.add_heading('Round rules and scoring',1)
p('The turn limit follows the supplied engine. 20Q asks questions through turn 20, then begins guessing. If a guess is wrong or close, the game can continue in bonus questions until the hard limit of 30 answers. The response “Close” leaves the current guess in the candidate set, while “Wrong” rejects it. A correct guess by question 20 records a 20Q win. A correct guess after question 20, or successfully stumping 20Q by the end of the bonus limit, records a Player Win.')
p('Each target has a response flag for each question. The port reads the flag’s yes/no side and confidence strength. Each answer response has a side, a bonus for matching candidates, and a penalty for contradicting candidates. Strong flags multiply the corresponding score change. Unknown contributes no bonus or penalty.')
table(['Response','Scoring side','Match bonus','Mismatch penalty'],[
('Yes','Yes','4','4'),('No','No','4','4'),('Unknown','Neutral','0','0'),
('Probably','Yes','3','1'),('Doubtful','No','3','1'),
('Sometimes','Yes','2','0'),('Rarely','No','4','2'),
('Usually','Yes','4','2'),('Depends','No','2','0'),
('Irrelevant','No','1','0'),('Partly','Yes','2','0'),('Maybe','Yes','1','0')
])
p('The implementation calculates a running score for every target. After each answer it sorts non-rejected targets from highest score down, using their original database order to settle ties. A target remains alive when its bonus is at least its penalty. The live “in play” count reports those alive targets. The active shortlist is drawn from the highest-ranked candidates and uses the engine’s threshold rules.')

doc.add_heading('How it chooses the next question',1)
p('The question picker evaluates each unanswered question against the active shortlist. Each target’s active weight contributes to either the yes or no side. Strong answer flags count three times in this split calculation. The picker scores a question as twice the smaller side minus the larger side, which favors a balanced split. It retains the six best questions and asks the highest-scoring one, with original question order breaking ties.')
p('The gameplay preset defaults to Random. In a normal round, A starts with an opening question selected from all 365 using a pseudo-random value derived from the Game Boy divider and scanline registers. START begins self-play. Random self-play chooses a target from the database and also randomizes its opening question. Deterministic mode uses the packer-computed opening question in normal play and repeats the first database target with that same standard opener in self-play. After the opening response, the picker recomputes its six-question shortlist from the active candidates as usual. The Brain menu also offers Randomize question, which chooses a fresh question from those not yet asked and returns to play. Random question selection changes only which question is asked; it does not alter answer flags, response scoring, candidate weights, or the question-selection calculations.')

doc.add_heading('Brain menu and statistics screens',1)
table(['Screen','What it shows'],[
('Live ranking','Scrollable list of top candidates, current in-play count, score, and movement since the prior ranking snapshot. Selecting a target opens its detail card.'),
('Look Ahead','Previews Yes/No or Right/Wrong/Close branches, including in-play count, leader, and the next likely question or guess. The player may commit the chosen branch.'),
('Question shortlist','The six current question choices, each with yes count, no count, and split score. A forced random question appears first.'),
('Brain map','The target scatterplot with candidate status and leader/track highlighting. A second mode shows the answer-flag split for the chosen question.'),
('Target catalog','Browse objects by index or search by name prefix. Target detail includes current rank, bonus, penalty, total score, and expected answer strength when relevant.'),
('Tracked object','Keeps one chosen target available for status inspection and map highlighting.'),
('Round timeline','Moves through recorded answer and guess events, with branching after rewinding. Rounds played after an already-recorded result are practice.'),
('Lifetime record','Shows 20Q Wins and Player Wins, stored in cartridge RAM.'),
('Web replay codes','The Brain menu can import a replay code to reproduce a web round.'),
('Randomize question','When a question is active, chooses a fresh unanswered question at random and returns to play.'),
])
p('The map is not a decorative approximation of a newly invented layout. The ROM includes the source layout coordinates, scaled to fit the Game Boy display. Since the DMG screen is 160 × 144 pixels, the plotted map uses a compact point field and a small textual legend.')

doc.add_heading('Four shades on a DMG',1)
p('The original Game Boy display is monochrome, but it supports four mapped grayscale levels through its background palette. The port assigns information to all four levels. In the split view, the four combinations are strong no, weak no, weak yes, and strong yes. The rank view marks rejected targets, ruled-out targets, active candidates, and the leader or tracked object with different levels. The selected palette maps the four pixel values to white, light gray, dark gray, and black.')
p('At this screen size, several targets can land on the same map pixel. The map renderer resolves overlapping points so the more emphasized classification remains visible. The map should therefore be read as a compact cluster visualization rather than a one-pixel-per-target inventory.')

doc.add_heading('How the port fits into Game Boy hardware',1)
doc.add_heading('ROM banks and data organization',2)
p('The ROM image is 1,048,576 bytes. It uses an MBC5 mapper so the CPU can switch 16 KiB ROM banks into the address window at 0x4000–0x7FFF. The matrix is stored in two orientations because one access pattern is efficient for scoring every target after a single answer, while the other is efficient for scanning all questions for each active candidate.')
table(['Stored content','Packing / use'],[
('Question-oriented matrix','For each question, 3,083 target flags are packed at two bits per target. This makes one complete scoring pass a sequential scan.'),
('Target-oriented matrix','For each target, 365 question flags are packed at two bits per question. This supports candidate-weighted scans during question selection and per-target inspection.'),
('Text strings','Target and question text is stored in banked strings with a small bank/address index per string.'),
('Scatterplot coordinates','Each target has compact scaled X/Y coordinates, allowing the original layout to be redrawn on the Game Boy.'),
('Alphabetical catalog index','A separate sorted target index supports prefix lookup without sorting the full catalog at runtime.'),
])
table(['Bank range','Contents and access pattern'],[
('1–19','Question-major packed flags. Each question column uses 771 bytes, and up to 20 columns fit in one 16 KiB bank.'),
('20–44','Target-major packed flags. Each target row uses 92 bytes, and 128 rows fit in one bank.'),
('45','Three-byte string pointers containing a bank number and address for each target and question.'),
('46–54','Banked NUL-terminated target and question strings.'),
('55','Two-byte scaled X/Y map coordinate per target.'),
('56','Two-byte target indices sorted alphabetically for catalog prefix search.'),
('57–63','Remaining physical bank slots in the 1 MiB MBC5 image.'),
])
p('Each matrix cell is reduced from the source nibble to a two-bit flag. One bit records yes versus no. The other records strong versus weak, based on the source confidence value. The response weights remain in the native program’s small lookup tables.')
p('The packed flags retain the two properties needed by the engine: the response side and whether that side is strong. This avoids storing verbose answer labels in every target-question cell. At 3,083 × 365, the raw pairwise relationship has 1,125,295 cells. Two bits per cell require roughly 281 KiB for one orientation before banking and alignment. The port stores both orientations, so the duplicated packed matrix is still comfortably inside a 1 MiB ROM.')
doc.add_heading('Working RAM and cartridge save RAM',2)
p('The Game Boy has a small internal working RAM budget. This port keeps the current per-target score array, ranking workspace, question flags, active group, event history, and display strings in working memory. A 16-bit score for each of 3,083 targets alone occupies 6,166 bytes. This makes memory organization a central design constraint.')
p('The MBC5 cartridge configuration also exposes 32 KiB of RAM in four switchable 8 KiB banks. The port uses it as scratch space for ranking order, histogram counts, rejected-target flags, question split accumulators, score backups used by the map, and the persistent lifetime record. The code overlays these work areas because the screens use them at different times. On an emulator, the save file represents that battery-backed cartridge RAM.')
table(['Working area','Approximate size','Purpose'],[
('Per-target scores','6,166 bytes','One signed 16-bit score for each of 3,083 targets.'),
('Question status','46 bytes','One bit per question records whether it has already been asked.'),
('Active target group and weights','About 80 bytes','The current shortlist of up to 20 candidate targets and their question-selection weights.'),
('Round log','126 bytes','Up to 42 compact question/response or guess/feedback events.'),
('Ranking scratch','About 1 KiB','Histogram bins and target ordering in cartridge RAM.'),
('Question splits','About 1.5 KiB','Yes/no weighted totals for every question, in cartridge RAM.'),
('Map scratch','About 1.9 KiB','Four-shade tile pixels and a point occupancy buffer, in cartridge RAM.'),
('Persistent record','8 bytes plus signature','Two 32-bit lifetime counters and a format marker.'),
])

doc.add_heading('CPU work',2)
p('Each answer scans all targets, updates their scores, rebuilds the ranking, refreshes the active candidates, and evaluates the question set before presenting the next question.')


doc.add_heading('Port implementation outline',1)
p('The native build is written in C for GBDK-2020 4.4.0. A Python packer reads the web database, extracts each cell’s side and strength, builds the two matrix layouts, stores text and map coordinates, and generates the opening shortlist. GBDK compiles the Game Boy program. A finishing step inserts the packed data into the cartridge banks and writes the cartridge header fields.')
table(['File','Role'],[
('full/main.c','Game loop, scoring, ranking, question selection, replay, UI, cartridge RAM use, and map renderer.'),
('full/pack.py','Reads the supplied JavaScript data/layout and emits banked packed data plus the opening shortlist.'),
('full/finish.py','Combines compiled program and generated data banks into the final ROM, then sets title, checksums, and header.'),
('full/build.sh','Runs the data packer, GBDK compiler, and ROM finishing step.'),
('websrc/engine.js','Reference JavaScript scoring, answer response table, phase transitions, ranking, and question selector.'),
('websrc/app.js','Reference web interface including timeline, candidate table, look-ahead branches, map and replay code.'),
('websrc/data(2).js','The supplied target/question strings, response labels, and packed source matrix.'),
('websrc/layout.js','Source target scatterplot coordinates used by the brain map.'),
])

doc.add_heading('Validation and known caveats',1)
p('A 42-event emulator comparison checked every target score, the in-play count, the six-question shortlist, and guesses against the JavaScript engine. The sequence included the 20-question transition, bonus turns, and Wrong and Close guess feedback. All compared values matched. The emulator check also covered the four map shades and all 12 answer choices.')

p('The parity comparison covered one mixed-response sequence. Some map pixels represent multiple objects because the source coordinates are compressed to the DMG resolution.')

doc.add_heading('Building and running',1)
p('The source archive includes the C implementation, Python packing scripts, the supplied web assets used by the packer, and a short build guide. Install GBDK-2020 4.4.0 and Python 3, extract the source archive, and run the build script with GBDK_HOME set to the extracted GBDK folder. The result is a 1 MiB 20Q Game Boy ROM.')
p('Use an emulator or flash cartridge configured for an MBC5 ROM with battery-backed RAM. Preserve the emulator’s cartridge save file to retain the lifetime record. The ROM is built for original DMG behavior and uses no color-only features.')

doc.add_heading('Credits and source notes',1)
p('Game Boy port and this technical write-up by Tyler Hartman. The JavaScript web game is by Jordan Scales, published at 20q.jordanscales.com. The original creator and inventor of the 20Q AI game is Robin Burgener, who began the project in 1988. The supplied source assets are included in the companion archive so the packer can reproduce the ROM’s data banks.')
p('Source references: ')
para=doc.add_paragraph();link(para,'Jordan Scales’s 20Q web game','https://20q.jordanscales.com');para.add_run(', ');link(para,'Show HN project announcement','https://news.ycombinator.com/item?id=50600941');para.add_run(', and ');link(para,'Robin Burgener’s inventor Q&A','https://20q.net/rbqanda.html');para.add_run('.')


doc.save(out)

print(out)
