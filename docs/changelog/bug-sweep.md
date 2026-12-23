Claude Desktop extension: **0.22.0** (was 0.21.0).

### A sweep for bugs across both plugins

**Fixed**
- **Saving**: a save, a preset or a category written on a full disk is refused, saying so, and the project stays as it
  was with every version; the plugin or its host ending, or the power going, in the middle of a save leaves the project
  as it was before the save or as it is after it. Two copies of the plugin that save one project at the same moment both
  keep their version.
- **Saving**: a project's file (or the usage history, the links to git remotes, the starred projects, the chat's
  settings) that another program holds for a moment is kept and read again, in place of being taken for a missing one. A
  save that would make a project larger than the plugin can open again (128 MB) is refused, saying what to do.
- **Exports**: a package, a zip, a bundle or Claude's files onto a full disk say they failed and leave no cut-off file.
- **Opening a project**, or applying another project's preset, asks first when the program in the editor was never saved
  in any project, as it already did with a project open. A session saved with changes no version holds opens marked
  (edited).
- **Projects on Linux**: saving or deleting a project leaves another whose name differs only in capitals as it is, and a
  project renamed after a copy of it was made keeps its chats and its git link.
- **Projects in git**: a version saved while Pull fetches, or after it found that both sides changed, is merged or
  pushed instead of being passed over. A pull no longer puts the remote's older presets, description, author, category
  or tags over the ones you changed; a preset changed on both sides is kept twice ("Bright" and "Bright 2"), and the
  card says whose is which.
- **Projects in git**: what you commit in the working folder yourself is taken in as a version by the next button you
  press, instead of being undone by the next Push. A file you changed there and did not commit is named and left alone,
  and with another branch checked out the card says so and changes nothing.
- **Projects in git**: Cancel, or closing the plugin, while git works no longer leaves a lock or a half-written folder
  behind. Your own git ignore rules leave no file of the project out of its commits, .DS_Store and Thumbs.db stay out of
  them, and a file renamed only in case reaches the repository from a Mac or Windows.
- **Projects in git**: a repository file you have not edited stays exactly as it was, accented letters and line ends
  included; deleting a project's newest version no longer gives its number to the next save, which a linked project then
  never pushed.
- **Imports**: a damaged .zip, a project made to nest its data thousands of levels deep, or a small .zip that would
  unpack to far more than a project can hold is refused in words, where it could close the host. A bundle comes in one
  project at a time, so a large one needs far less memory.
- **Imports**: a file with accented letters or Windows line ends comes in as the editor holds it, and the plugin says
  which file changed and how. A tab named README.md or project.json keeps its own text through Export source (.zip) and
  Import.
- **A/B** with the same dials for both keeps every dial by its name, however it ends, so listening to a version with
  other parameters leaves your dials where you set them. Keeping a version brings its samples and MIDI mappings with it,
  and says so first when that would drop a sample no version holds (again when another came since). A session saved
  during an A/B opens as Close would leave it.
- **Sessions**: a Run still waiting when the host loads a session, a preset or an undo is dropped, where it could play
  over the session's program and be saved in its place; a program that stops while one loads no longer leaves the plugin
  compiling for ever. A session whose program does not compile in this version keeps that program and its dial values
  when the host saves it again.
- **Dials**: saving, applying a preset or pressing Run right after opening a version, keeping an A/B side or loading an
  example takes the dials that belong to it. The preset you applied stays named in the top bar after a save when no dial
  has moved.
- **Dials**: a value typed in the host with a unit that starts with k ("80 km/h", "2 kHz") is that value, and an `int`
  with a very wide range, such as `range(0, 2147483647)`, shows its value on the panel. A parameter whose name is longer
  than 31 characters can be named in a `.gui` file, a `#pragma panel` line and `#pragma mono`.
- **Decimal commas**: on a system whose language writes 0,5 (German, French and others), programs, `.gui` files,
  shaders, RANDOM's programs, projects in git, trace's CSV and typed values read and write numbers as anywhere else.
- **Notes**: a key held while you RUN a program starts on the new one with that program's own dials and the host's
  tempo, position and wheels; a note's `start`, `stop` and `legato` read a dial that moves in the same block. A RUN or
  an A/B switch while a dial moves no longer clicks.
- **A program that stops as it begins**: the one before plays on with its dials gliding, its held keys at its own dial
  values, every note given its `stop`, and its circuits' switches where you put them, without a click.
- **Samples and MIDI learn**: a sample added while Claude removes or renames another stays. A dial on a 14-bit control
  no longer drops to its least when the controller sends the fine half alone, and turning a learned control while
  another program lands moves only its own dial.
- **The folder (FOLDER)**: opening a session older than its folder's files, or another program that takes the same
  folder, keeps each file it replaces or removes in the folder's `.conflicts/`. A full disk leaves the folder's files
  whole, a folder that cannot be read for a moment no longer closes tabs, a file saved as UTF-16 is left alone with a
  note, and a byte order mark is left out. A folder whose disk goes away and comes back takes up what you changed and
  closed meanwhile, and another plugin's files never mix into your program.
- **The code editor**: a change Claude, the folder or an opened version makes to a file keeps the caret, the selection
  and the scroll where they were. The completion list closes when the caret leaves its word or its file changes, so
  Return no longer writes a completion over other code, and the wheel scrolls it.
- **Find and replace**: quick clicks on Next, Previous and Replace no longer edit the text under them, Replace moves on
  past a match that already reads as the replacement and never changes the wrong characters, and Cmd-G goes on after the
  bar is closed, in all files too.
- **The code editor**: lines moved to the end of a file stay one block, Cmd-[ outdents a line that starts with a tab,
  and on Windows and Linux Ctrl-Space opens the completion list, Ctrl-H the replace row, Ctrl-J the panel under the
  code, and Ctrl-G goes to a line while the find bar is closed.
- **Format and completion**: Format twice changes nothing more, keeps the blank lines of a skipped group, and works on a
  file whose comment holds a line of only spaces. An element of a 2-D array completes and hovers, and hover and go to
  definition take a module's members from the file the program includes.
- **`#pragma` lines** inside a `/* */` comment are left out, as the rest of the comment is, and the Projects card's
  preview reads them as the panel does.
- **The schematic**: moving, nudging, turning or mirroring several parts moves them as one and keeps their wires; four
  turns or two mirrors put them back where they were; undoing the first gesture on a netlist without a drawing puts
  every part back; a part that cannot be dropped somewhere shows so while you drag it.
- **The schematic**: a double-click on the probe card, a lane, its unpin or the toolbar no longer reaches a dial or a
  part under it, a value that goes on on a + line is changed whole, stepping a capacitor up from 820mF gives 1 and not
  1F (a femtofarad), and a netlist with damaged or very long wires opens at once.
- **Play this circuit** says so when the netlist's module has a name the program itself uses, and a double-click on it
  plays the circuit instead of playing and undoing it.
- **`.gui` interfaces**: a shader that is not built and is 20 px wide or less no longer hangs the editor. A trackpad on
  macOS turns a control in proportion, Shift with a mouse's wheel turns it finer, wrapping rows and `maxwidth=` make
  room for every line, and a control a run hides or changes while you drag it stays where you left it. A right-click
  plays no note and resets no dial.
- **Screen readers**: moving onto a button, a tab, a row or a cross no longer presses it, in the editor, its cards and
  the key dialog, and a press on a field puts the keys in it. EXPORT's boxes and each line of the website's offer can be
  ticked and unticked with one.
- **One press, one answer**: a double-click on Delete, Open or Save in PROJECTS, on Open in Compare, on Keep in A/B or
  on the Git card's Disconnect only asks its question, where its second click answered it and could delete a project for
  good; a held Return answers none either.
- **The panel**: a double-click on a sample's cross removes that sample alone and touches nothing that comes up in its
  place; Delete and Rename in the chats' menu act only on the chat they asked about; a double-click or the wheel over
  the website's offer no longer reaches the dial under it; the code window's gear opens Settings, and its explorer has
  the CLAUDE DESKTOP section.
- **PROJECTS and EXPORT**: Delete always asks first, and a question asked about a project never acts on another one
  after the choice changed. Export keeps a project's tags as they are when nothing was typed, and can be closed when its
  edits cannot be saved, saying why.
- **The Git card** opened again while its push, pull or check runs still offers Cancel, and says how the last one ended,
  in git's own words.
- **The chat**: a chat goes on after a web search that was stopped, failed or was cut off, where every later message
  used to be refused; one already stuck this way works again. A tool call that arrives damaged is sent back to Claude to
  write again, and a local server's several calls at once all run.
- **The chat**: the usage record and a reply's cost count one-hour cache writes at their own price and the cached part
  of a summarized conversation, and the line under the message box is the shown chat's. Opening another chat shows its
  end, and line breaks in errors, questions and notes are shown.
- **The chat**: while its settings file cannot be read, so that the provider you chose is not known, the first message
  stays in the box and the chat says why, in place of going to Anthropic; sent again, it goes there.
- **Claude's edits**: a diff puts new lines before the blank line they belong to and never joins two lines, and a search
  of a file with very long lines reads on to the line found.
- **What Claude measures**: brightness, pitch, distortion and aliasing count both channels, so a sound with one side
  inverted no longer reads silent, nor an effect that distorts the two sides in opposite ways clean. Wide stereo sounds
  may read a little differently; sounds alike on both sides read as before. DC is the larger channel's.
- **What Claude measures**: a recording that ends with a key still down is measured over the notes you played, a balance
  check fails when one channel is silent, and `compare` finds the delay between sounds that start after some silence.
  `view_sound` draws silence dark.
- **Tuning dials**: the search goes on until its renders are spent when most settings measure alike, starts from silence
  too, and counts only the goals it searched for.
- **Claude's `run_function`** refuses the program's own `end`, and a method of a module that holds a pointer on an
  instance of its own: both could crash the host. So could an `export` given to `trace` as thousands of nested
  brackets, now refused.
- **Claude Desktop**: after your DAW restarts, Claude reaches the plugin at once, also while a program the DAW had
  started still runs; on Linux it finds the open plugins from a client that passes few environment variables, and a DAW
  that is stopped no longer keeps the server from answering. Asked what changed since it last looked, the plugin reads
  its place in the history whole, where it could take a good one for unknown and send everything again.
- **The factory projects** and the update check: turning either off ends a request under way, answers given while the
  plugin closes are kept, a dropped download goes on from the files it has, and updating the plugin keeps the factory
  projects you have, offline too. On Linux, closing the plugin no longer waits for a name lookup.
- **Windows**: shaders, the usage page, git, Claude's pictures and the renderer work under an account name or in a
  folder with letters outside ASCII. The installer waits for files an antivirus still has open.
- **Windows and Linux**: the footer, the status line and RANDOM's programs name your own keys (Ctrl-Return), and Ctrl-,
  opens Settings in the Standalone. RANDOM's seed gives the same program on every system.
- **Linux**: the code window keeps its place, takes your typing as soon as it opens, and no longer floats over the
  host's windows.
- **Mac installer**: a home folder that is a link to another disk works, and the words about the administrator's
  password go once you have given it.
- **The headless renderer** writes into `/dev/null`, a pipe or `/dev/stdout` as it is and through a link to the file it
  names, and exits 1, saying why, when it cannot read or write.
- **Damaged text** from outside (a proxy's error page, a package, a git repository's `project.json`, a file name from
  another system) no longer crashes the host: each byte that is no character shows as a replacement mark.
- **`biquad.fm`** keeps its gain and stays stable at corners of a few Hz at high sample rates.

**Changed**
- While the output guard acts, its words (NAN, CLIPPED) stand in the CPU load's place, clear of the Code / Panel switch;
  the status bar says them whole, with the load, under the pointer.
- Fast is no longer offered on Claude Opus 4.8, whose fast mode has ended; on Claude Opus 5.6 and Sonnet 5.6 a request
  the model declines is carried on by another model, as on the 5.5 models.
- On Linux, the Standalone keeps its settings in `~/.config/<Name>.settings`; the file from an earlier version is moved
  there.
- `grid` with a column count outside 1 to 32 takes the nearest and says so in a note.
