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
- **Projects in git**: Keep mine and Take theirs keep both sides' changes to files that are not the project's (a
  licence, a README, your notes). A Connect cancelled or cut off as the repository took the push can be pressed again,
  a Disconnect stands while a push still runs in another window, and a working folder you deleted is made again by the
  next Push, Pull or Check.
- **Projects in git**: Pull, a merge and Take theirs never write over a file of yours in the working folder, even one
  your ignore rules hide from git: the card names it, and nothing is saved until you move it. A file that stands where
  a version needs a folder is named by Push before anything is written.
- **Projects in git**: a copy of a project's file made in the file manager no longer pulls, pushes or disconnects in
  the original's place, and two hosts open at once keep each other's git links, starred projects and folded groups.
- **Imports**: a damaged .zip, a project made to nest its data thousands of levels deep, or a small .zip that would
  unpack to far more than a project can hold is refused in words, where it could close the host. A bundle comes in one
  project at a time, so a large one needs far less memory.
- **Imports**: a file with accented letters or Windows line ends comes in as the editor holds it, and the plugin says
  which file changed and how. A tab named README.md or project.json keeps its own text through Export source (.zip) and
  Import.
- **Imports**: a project made by someone else can no longer write files outside the plugin's folders: shader files
  named by paths come in with ordinary names. A small package made to unpack into far more than any project holds is
  refused, saying so, where it could freeze the host and take gigabytes of memory, and so is project data with damaged
  text.
- **Projects**: a damaged project file keeps what can be read: its accented letters, every version when their numbers
  are given twice or far too large, and a dial value too large for a dial reads the same after a save. One with more
  than sixteen files in a version exports a .zip that imports again.
- **A/B** with the same dials for both keeps every dial by its name, however it ends, so listening to a version with
  other parameters leaves your dials where you set them. Keeping a version brings its samples and MIDI mappings with it,
  and says so first when that would drop a sample no version holds (again when another came since). A session saved
  during an A/B opens as Close would leave it.
- **Sessions**: a Run still waiting when the host loads a session, a preset or an undo is dropped, where it could play
  over the session's program and be saved in its place; a program that stops while one loads no longer leaves the plugin
  compiling for ever. A session whose program does not compile in this version keeps that program and its dial values
  when the host saves it again.
- **Sessions**: a damaged session or preset, or one made to do harm, can no longer close or hang the host as it loads:
  it is refused, and the plugin stays as it was. Sessions with very large files load without a pause, and one whose
  data holds a part twice keeps your edits.
- **Sessions**: a project or an example you open while the host is still loading a session stays open, with its own
  program, dials and chat; the session's project no longer takes its name, where the next save wrote your program into
  the other project.
- **Dials**: saving, applying a preset or pressing Run right after opening a version, keeping an A/B side or loading an
  example takes the dials that belong to it. The preset you applied stays named in the top bar after a save when no dial
  has moved.
- **Dials**: a value typed in the host with a unit that starts with k ("80 km/h", "2 kHz") is that value, and an `int`
  with a very wide range, such as `range(0, 2147483647)`, shows its value on the panel. A parameter whose name is longer
  than 31 characters can be named in a `.gui` file, a `#pragma panel` line and `#pragma mono`.
- **Dials**: a project version, an example, a random program, an A/B side or a session the host loads sounds at its
  own dials from its first moment, where it played a burst at the dials of the program before. A session saved while a
  version still compiles, or just as a Run lands, holds that program and its own dials.
- **Dials**: a dial, a `.gui` control or a circuit's knob you hold while a program lands that has another dial in its
  place is let go, and a click, a key, a MIDI menu or a dropdown left open at that moment no longer changes another
  dial. The keyboard's focus stays with its dial.
- **Saving**: a version or a preset saved while a session loads, or with a program open that does not compile in this
  version, keeps that program's own dials, samples and MIDI mappings in place of those of the one still playing.
- **Dials**: `nan` typed in the host sets a dial's default, and a dial the host wrote an invalid value to is saved
  where it was.
- **Decimal commas**: on a system whose language writes 0,5 (German, French and others), programs, `.gui` files,
  shaders, RANDOM's programs, projects in git, trace's CSV and typed values read and write numbers as anywhere else.
- **Notes**: a key held while you RUN a program starts on the new one with that program's own dials and the host's
  tempo, position and wheels; a note's `start`, `stop` and `legato` read a dial that moves in the same block. A RUN or
  an A/B switch while a dial moves no longer clicks.
- **Stopping and starting**: when the host stops the plugin and starts it again, or prepares it for an export, the
  program starts as new: no echo or reverb from before the stop comes out of silence or at the head of a bounce. A key
  or the pedal held while the audio device, buffer size or sample rate changes no longer counts as held afterwards,
  and the synth goes silent when the host resets it.
- **A program that stops as it begins**: the one before plays on with its dials gliding, its held keys at its own dial
  values, every note given its `stop`, and its circuits' switches where you put them, without a click.
- **A program that stops** beside a Run that fails: that Run keeps its own errors in the problems list and for Claude,
  the last program that worked plays again, and with none to go back to the status line and Claude say that nothing
  plays.
- **A Run that does not compile right behind one that does**: the editor, Claude, the A/B and a saved session have the
  program that plays, its dials and its interface, where they stayed on the one before it.
- **A loop that never ends** stops the program with its message however it is written (a forgotten `++k`, one that
  counts the wrong way or steps past its `!=` end, a flag never set), where some crashed or hung the host. An int
  divided by 0, or `%` 0, no longer ends the host on Windows and Linux: `x / 0` is 0 and `x % 0` is `x`, as on Apple
  silicon.
- **Programs**: `(int)(1000.0f / rate)` with the dial at 0 no longer crashes the host once the dials rest, an int that
  overflows wraps in the program and its frozen copy alike, and a very long expression, a long chain of `else if` or
  of functions that call one another compiles at once. A program whose `init` or `end` needs a large stack (a big
  local array, a deep recursion) no longer crashes the host. One whose voices and Shared would take more than 1 GB is
  refused with an error at its largest field.
- **Samples and MIDI learn**: a sample added while Claude removes or renames another stays. A dial on a 14-bit control
  no longer drops to its least when the controller sends the fine half alone, and turning a learned control while
  another program lands moves only its own dial.
- **MIDI learn**: a learned control recorded in the track moves its dial in an offline export as it does in playback,
  where the exported file had the dial standing still.
- **Samples**: a float WAV with broken values in it (not a number, infinite, or far too large to be sound) plays,
  silent at those values, and ASSETS says how many there were. `compare` with such a target compares the sound, where
  it called the whole file silent.
- **The folder (FOLDER)**: opening a session older than its folder's files, or another program that takes the same
  folder, keeps each file it replaces or removes in the folder's `.conflicts/`. A full disk leaves the folder's files
  whole, a folder that cannot be read for a moment no longer closes tabs, a file saved as UTF-16 is left alone with a
  note, and a byte order mark is left out. A folder whose disk goes away and comes back takes up what you changed and
  closed meanwhile, and another plugin's files never mix into your program.
- **The code editor**: a change Claude, the folder or an opened version makes to a file keeps the caret, the selection
  and the scroll where they were. The completion list closes when the caret leaves its word or its file changes, so
  Return no longer writes a completion over other code, and the wheel scrolls it.
- **Typing beside Claude**: the tab you type in stays shown when Claude edits another file, which shows once you have
  paused for two seconds, so your words no longer land in it. When you and Claude change one file at the same moment
  in different lines, both changes stay.
- **Find and replace**: quick clicks on Next, Previous and Replace no longer edit the text under them, Replace moves on
  past a match that already reads as the replacement and never changes the wrong characters, and Cmd-G goes on after the
  bar is closed, in all files too.
- **The code editor**: lines moved to the end of a file stay one block, Cmd-[ outdents a line that starts with a tab,
  and on Windows and Linux Ctrl-Space opens the completion list, Ctrl-H the replace row, Ctrl-J the panel under the
  code, and Ctrl-G goes to a line while the find bar is closed.
- **Format and completion**: Format twice changes nothing more, keeps the blank lines of a skipped group, and works on a
  file whose comment holds a line of only spaces. An element of a 2-D array completes and hovers, and hover and go to
  definition take a module's members from the file the program includes.
- **Errors as you type** are marked also when an older check, or another window's, was still on its way.
- **`#pragma` lines** inside a `/* */` comment are left out, as the rest of the comment is, and the Projects card's
  preview reads them as the panel does.
- **The schematic**: moving, nudging, turning or mirroring several parts moves them as one and keeps their wires; four
  turns or two mirrors put them back where they were; undoing the first gesture on a netlist without a drawing puts
  every part back; a part that cannot be dropped somewhere shows so while you drag it.
- **The schematic**: a double-click on the probe card, a lane, its unpin or the toolbar no longer reaches a dial or a
  part under it, a value that goes on on a + line is changed whole, stepping a capacitor up from 820mF gives 1 and not
  1F (a femtofarad), and a netlist with damaged or very long wires opens at once.
- **The schematic**: a menu left open while Claude edits another netlist no longer deletes, turns, renames or pastes
  in that one. The files dropdown shows the file you chose by name.
- **Play this circuit** says so when the netlist's module has a name the program itself uses, and a double-click on it
  plays the circuit instead of playing and undoing it.
- **Circuits**: saving a session, an autosave, an undo point and Cmd-S no longer stall with a circuit in the program,
  nor after a part is moved in the Schematic view. Play this circuit says why when the synth cannot play a netlist
  whose input, pot or switch is named Osc or Adsr.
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
- **The input's meters and spectrum** come down again after one enormous sample from an unstable plugin before the
  effect, where they stood at the top for as long as the editor was open.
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
- **The chat**: a host that loads a session, a preset or an undo step on a thread of its own while the chat is in use
  no longer freezes or crashes, and a message sent at that moment stays in its chat or in the box. One project's chat
  open in two hosts is kept as two when both save at once, neither losing its words.
- **The chat**: on Linux and Windows a damaged JPEG or GIF is refused or opened as far as it can be read, where it
  could close the host, and one cut short in a download shows what was read of it.
- **The chat**: a long conversation that was summarized goes on with a Claude model that takes no summaries of its
  own, a proxy's error page is shown with its accents, and a new list item or quote has a line of its own before its
  words arrive.
- **Other model providers**: a model that calls a tool by a made-up name is told the exact names to use, and the chat
  goes on with any provider afterwards. An answer whose server splits an emoji in two keeps all its words, and when a
  piece cannot be read at all the chat says that words may be missing.
- **Claude's edits**: a diff puts new lines before the blank line they belong to and never joins two lines, and a search
  of a file with very long lines reads on to the line found.
- **Claude** sees the panel as it is right after it moves a dial or runs a program.
- **What Claude measures**: brightness, pitch, distortion and aliasing count both channels, so a sound with one side
  inverted no longer reads silent, nor an effect that distorts the two sides in opposite ways clean. Wide stereo sounds
  may read a little differently; sounds alike on both sides read as before. DC is the larger channel's.
- **What Claude measures**: a recording that ends with a key still down is measured over the notes you played, a balance
  check fails when one channel is silent, and `compare` finds the delay between sounds that start after some silence.
  `view_sound` draws silence dark.
- **What Claude measures**: a check, a tuning or a sweep that misses its goal by a hair shows it in as many decimals
  as it takes, and a value exactly its tolerance away from its target passes. Samples of a recording's input that are
  not numbers count as 0, and the report says how many there were. `trace` gives a value that runs away as numbers and
  rising bars, and says so when it is asked about a moment past the end.
- **Tuning dials**: the search goes on until its renders are spent when most settings measure alike, starts from silence
  too, and counts only the goals it searched for.
- **Tuning dials**: settings that met every goal are kept, reported and set, never others that miss one by a little.
- **Claude's `run_function`** refuses the program's own `end`, and a method of a module that holds a pointer on an
  instance of its own: both could crash the host. So could an `export` given to `trace` as thousands of nested
  brackets, now refused.
- **Claude's `run_function`** no longer crashes the host when the function has a large local array, recurses deeply,
  or reads or writes outside its array at an index the call gives it: the call stays in memory of its own, and Claude
  is told when it wrote there.
- **Claude Desktop**: after your DAW restarts, Claude reaches the plugin at once, also while a program the DAW had
  started still runs; on Linux it finds the open plugins from a client that passes few environment variables, and a DAW
  that is stopped no longer keeps the server from answering. Asked what changed since it last looked, the plugin reads
  its place in the history whole, where it could take a good one for unknown and send everything again.
- **Claude Desktop**: a call whose text cannot be read (an escaped NUL, half of an emoji, brackets nested without end)
  is answered at once with what is wrong, where it hung until Claude Desktop gave up.
- **The factory projects** and the update check: turning either off ends a request under way, answers given while the
  plugin closes are kept, a dropped download goes on from the files it has, and updating the plugin keeps the factory
  projects you have, offline too. On Linux, closing the plugin no longer waits for a name lookup.
- **Windows**: shaders, the usage page, git, Claude's pictures and the renderer work under an account name or in a
  folder with letters outside ASCII. The installer waits for files an antivirus still has open.
- **Windows and Linux**: the footer, the status line and RANDOM's programs name your own keys (Ctrl-Return), and Ctrl-,
  opens Settings in the Standalone. RANDOM's seed gives the same program on every system.
- **Linux**: the code window keeps its place, takes your typing as soon as it opens, and no longer floats over the
  host's windows.
- **Linux**: a file whose name is not in UTF-8, in a folder Claude brings in, in the projects' folder or beside
  trace's exports, no longer damages the plugin's memory.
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
- A program's `init` runs again whenever the host prepares the plugin after it has played, at the same sample rate
  too: its fields start at 0 again, a looper's recording with them.
- `(int)` of a float past an int's range is the nearest int, and 0 for a value that is not a number, on Windows and
  Linux as on Apple silicon. On Intel and AMD processors a program that makes many ints of floats takes a little
  longer (about 1% on average, at most about 10%), and so do some loops that step by more than one.
- A circuit whose netlist has not changed is not worked out again: a check while typing, a Run and loading a session
  in the same host are quicker with a large netlist.
- A name Windows keeps for a device (`con`, `aux`, `nul`, `com1` and their like) or a file's name that ends in a `.`
  is no longer taken for a file, a sample or a new project, on any system, so that projects open and export on Windows
  too. A file or a sample saved under such a name before opens under one beside it (`aux_.fm`), with the lines that
  name it, and plays as it did.
