// PROBE name=plugin.chat timeout=360
//
// plugin.chat: the chat's agent (ChatAgent.h) over a real processor, against a scripted API (FakeClaude.h): nothing
// reaches the network, and the key folder is the probe's own.
//   PARSE    SseParser gives the same events however the stream is cut (every chunk size from 1 to 64; CR LF line
//            ends); MessageBuilder puts a message back together: a thinking block with its summary and signature, a
//            text block, a tool_use block whose input streamed in pieces, the stop reason and the usage, and the live
//            callbacks; a tool input that is not a JSON object is {} with its raw text in invalidToolInputs; an escaped
//            NUL and half a surrogate pair, in a text and in a tool's input, as U+FFFD each with every word beside them, a
//            whole pair as its character; an event that is no JSON counted, a keep-alive's word not
//   NOKEY    without a key a message ends at once with an error that asks for one (and for nothing else), and nothing
//            is sent
//   TURN     with a key, a message: Claude thinks, writes program.fm (a level control) and runs it, sets its dial, and
//            answers. The draft holds the program and it plays, the dial has the value, the conversation shows the
//            user's message, the thinking, the answer and what Claude did; the models are /v1/models's with adaptive
//            thinking, each with its levels
//   REQUEST  each request has the model, max_tokens (the model's own limit, from /v1/models), stream, adaptive
//            thinking (summarized), the effort, the system prompt cached for an hour, the automatic cache breakpoint,
//            the twenty-three tools each with eager_input_streaming (add_library_file's name an enum of the library's files), "fallbacks" and server-side compaction (its edit, trigger
//            (half the model's million tokens), its pause after a summary and instructions) with their beta headers for a model that takes them, the API version and the key, and
//            no temperature, top_p or top_k; it goes to api.anthropic.com with no other credential; the first message
//            carries the plugin's state; the history is append-only
//            (each request's messages begin with the previous request's, unchanged, signatures included) and the
//            tool results answer the tool calls by id
//   CHOICE   another model and level: the next request has them; a model that takes no fallbacks and no compaction
//            gets neither (and no beta header), and its own max_tokens; a level the model does not take is refused; a
//            change during a turn waits for the next
//   FAST     fast mode: off at first; the models that take it (Claude Opus 5.5 here, not Sonnet 5.5); a standard
//            request asks for no speed and has "fallbacks"; on, the request asks for "speed": "fast", without
//            "fallbacks" or their beta (and without fast mode's beta on Opus 5.5), the choice is stored, and the footer
//            says "fast" when the usage does; busy (a 429, again after one wait) the turn goes on at standard speed with
//            a note, fast mode still chosen; refused (a 400 about the speed) the turn goes on at standard speed and fast
//            mode is off; a model that takes no fast mode asks for no speed, nor does Opus 4.8, whose fast mode ended on
//            2026-11-30; Opus 5 (in preview) sends fast mode's beta; Fable 5.2, listed, takes fast mode without a beta,
//            and "fallbacks" (with their beta) at standard speed, as Opus 5.6 and Sonnet 5.6 do
//   TRIGGER  the summaries' trigger follows the model's window (/v1/models' max_input_tokens, kept with the model):
//            half of a million-token window, the API's default of 150,000 for a 200,000-token window and for a model
//            whose list says none; before the list answers (or when it cannot be read) the built-in models' million
//   INVALID  a tool call whose input is not JSON gets an INVALID_JSON error result, runs nothing, and the turn goes on
//   THROWN   an exception inside the plugin (fminus/Failure.h's seam): a tool that throws is its error result in words,
//            the turn going on; a turn that throws ends in words, the chat free, and the next message is answered; an
//            MCP call that throws answers its caller in words, and the next call is answered
//   LIMIT    a reply cut off at max_tokens with no tool call: a note, the reply in the history as it came (its thinking
//            and signature), and the turn goes on with a line that tells Claude; a second cut off in a row ends the
//            turn with a note, the history still valid, and the next message goes; a tool call cut off twice gets
//            error results and ends the turn too; at max effort the user's message carries the limit note, at medium
//            it does not
//   RETRY    an overloaded API (529, retry-after 1 s) is asked again and the turn completes
//   ERROR    a key the API refuses (401): the turn ends with the API's message, and the next message joins the
//            unanswered one (the roles keep alternating); a proxy's page that is no UTF-8 (403): its words read as
//            Windows-1252's, a stray byte in a page of UTF-8 alone, and the chat kept with them
//   REFUSAL  stop_reason refusal: the turn ends with an error entry; the answer stays in the history as text alone
//   FALLBACK a fallback block: a note; in the history it stays where it appeared, and before it only the text and a web
//            search with its result stay (no thinking, no call without its result); its beta goes with every request that
//            carries it, a fast one's too, which asks for no fallbacks
//   CONTEXT  the plugin's state names a file Claude has seen (as it wrote it) without its text; a file the user edited
//            goes with its text; when nothing changed no state goes at all
//   SEEN     the chat's Claude and Claude Desktop (MCP) keep their own records of the files they saw: a file Claude
//            Desktop wrote, and one it read after the user edited it, go to the chat with their text (the chat's Claude
//            never saw them); a file the chat's Claude wrote is new to Claude Desktop: get_status since shows the plugin's
//            own chat editing it, and the lines it added since the token (what Claude Desktop read before it is no
//            change); with the next token, nothing
//   LAYOUT   a netlist's drawing (its *@ lines) is invisible to the chat: a .cir goes without them, with a line saying
//            how many it left out; a change to them alone sends no state; with a dial moved too, the state says these
//            files play and sends no file again; get_status says these files; compare's source line says the same program
//   MEASURE  measure_output through the agent: its result is the render's report, with the dials asked for, its CPU
//            line the numbers alone
//   VIEW     view_panel through the agent: its result a PNG of the panel (and one of the whole editor) and a line of
//            what it shows, drawn on the message thread by the GPU on this Mac (the text says so; on Linux by
//            SoftRaster, the text saying why: common/Pictures.h); the user's view
//            stays; with the GPU forced off (editor/Picture.h's test hook), a picture still, the text saying each
//            shader shows as a striped placeholder and why; the saved session keeps no picture; a call cancelled while
//            its picture is drawn answers no other: the one asked for after it gets its own
//   PANELSTATE view_panel's values and at, over MCP on a processor of its own playing a program whose fields tell
//            the time: values draws a Shared field, a dial and the output's level as asked (the text says so, and what
//            the displays read), names the one that is no dial or field with the panel's fields, refuses a dial's word
//            it has not, and moves nothing that plays; at renders the program offline to 0.5 s, a scenario's move of
//            the gain on the way, and draws its fields (the seconds 0.500 in the instance and in Shared, the gain 0.80);
//            values over at; a moment past the render's end; a moment in the first host block metered from the first
//            sample (the effect's impulse at 0); at without seconds, past 20 s, with try_edits and values not an object
//            refused with no picture (plugin.chat.view_panel.at.png); at's dials_from as view_sound's: the gain moved
//            (G 0.90), then the defaults (G 0.50, the text's first line saying so); a snapshot, a window and base_hz
//            refused; a picture asked for right after a set_dial, and after a run_program that gives a dial another
//            range and adds one, with no poll of the message thread between: the picture asked for again once they
//            are in, to the byte; a dial a host wrote a NaN to at its last good value, in get_status and in at's
//   CIRCUIT  edit_circuit through the agent, on the Tube Screamer's netlist (screamer.cir, as pedal.cir) shown in an
//            editor's Schematic view: each command (add with and without at, place, connect, disconnect, set, rename, delete,
//            layout) gives apply's exact text, merged into the tab as one undo step, and the parts it changed flash; a
//            list with one bad command changes nothing and names it; an add without at gets a part line (placed beside
//            what it connects to); the view publishes its session pins, and a part with no part line keeps the place
//            they give it in Claude's block; a netlist with no *@ lines: the view publishes its terminals' places too,
//            and Claude's write keeps them; a gesture planted between the tool's read and its write is never
//            overwritten (the commands run again on the new text), a second fails ("pedal.cir changed while drawing: try
//            again"); nor is one made in the view no frame has synced yet (the view gives it to the processor at once);
//            the result holds generate()'s error and warning; a short netlist's result is its whole text, and
//            seen; a long one's (past 4,000 bytes) is seen when the result lists every line it changed and Claude had
//            seen the text it edited, not with more changed than it lists nor after the user's edit planted between
//            the read and the write; write_file of a netlist without *@ lines keeps the drawing and says so; view_panel's view
//            "schematic": a PNG at 100 % with every part labelled, its text giving each part line's place and the pins'
//            points; the user's view, file views and tab as they were
//   FILES    read_file by lines (exactly those, numbered, after the line count and version; to the end; past it
//            refused; numbers past an int's range clamped or refused), by a text (the lines that hold it with two
//            around each, groups apart; none); SEARCH: a regex (dsp/Regex.h: RE2's syntax over a table of patterns and
//            lines, \Q...\E's last character the one a repetition repeats; backreferences, lookaround, a**, a bound
//            past 1000, a pattern too large (its program, or the work of writing it out), \p and a range backwards
//            refused in words; nested counts of what writes nothing compiled at once; (a+)+$, (a|aa)+$ and (a*)*c over
//            100,000 a's and a b at most a few steps a character, in under a second, and a pattern of many states
//            stopped at its steps), find with no name in every file (a pattern: the count in each file, then each one's
//            line count, version and lines; a text and a pattern found in another case; none), a pattern in one file,
//            refused ones (a pattern it does not take, saying how to find the text itself; from with no name; no name
//            and no find), and a pattern of many states over a 30,000-character line stopped at its 20 million steps,
//            saying where, in one file and in every file (a line found before it: none counted only in the files
//            searched, and what was not searched named), the steps one budget across the lines and files of a call
//            (stopped in a second file where neither alone spends it); that line read by from and lines, and found in
//            one file and in every file: shown cut, its length said, a whole read named; a long line among a find's
//            context lines, with skip and in every file cut too, then the skip and context that read on past it; a part read is not the file seen, nor is an edit
//            after it (the next state sends it, with the user's line and the edit, and names unchanged a file read
//            whole), and an edit of a file seen is seen; edit_file's miss gives the closest passage, numbered, and what
//            differs (the characters; only the whitespace; a fragment of a long line, a letter off, gets that line), a
//            passage that occurs four times names its lines; a list with one bad edit changes nothing and names it; a
//            good one is one write the editor undoes in one step, its result the line count and version; `expected`
//            refuses a write after the user's edit, keeps it and shows its line (the result's first line naming the
//            edit), and with the version it gives the write goes; given the oldest of the versions kept, it still shows
//            the lines changed; edit_circuit's result gives its version, and an `expected` from before it is refused as
//            Claude's own change, and a version Claude Desktop's write gave as its, not the chat's; edit_file's files
//            (MULTI): one bad edit in the second file changes neither; files
//            beside name is refused; two files in one write, the result a line each and the tool's row naming both,
//            merged as one undo step across their tabs (Cmd-Z in either tab undoes both, Cmd-Shift-Z in the other
//            redoes both; a tab typed in since keeps its typing and its edit while the other's Cmd-Z undoes its own);
//            the user's typing planted between the read and the write is kept and the edits run again on it, and with
//            that file's expected nothing is written to either; the user's undo of Claude's edit back to a text it
//            read before: the edit's version refused as the user's change (twice), never Claude's own; a unified diff of two files (git's headers, a hunk
//            whose lines occur twice placed by its @@ line, a blank context line whose space was lost, a last line
//            without its line end) in one step Cmd-Z undoes; a hunk that misses gives the closest passage and changes
//            nothing; a diff that makes a file is refused; hunks of new lines alone go at the start and after a last
//            line with no line end; a hunk's lines occurring three times go to the occurrence nearest its @@ line, and
//            in another file only as the hunk before moved it; a context line that lost its space or was indented with
//            a tab, before -/+ lines, a bare @@ line and git's header-only blocks (a rename, an empty file made) are
//            refused, nothing changed; the list sent as a JSON string is read as the list; 42 hunks for one file go in
//            one call; undo through two multi-file changes and an edit of one file: Cmd-Z twice undoes both changes in
//            both files, Cmd-Shift-Z and Cmd-Y redo them though the tab's history went back past them; in a netlist's
//            Schematic view Cmd-Z undoes the change in both files and the drawing loses its part; a session loaded over
//            two tabs is one step; a fresh start ends the groups
//            ASCII: write_file's and edit_file's non-ASCII text held as the editor holds it (the draft, the version and
//            the tab one text, the result saying what changed), an edit_file on that version taken, and the editor's
//            tabs given back changing nothing (get_status since: nothing changed)
//            GREP: find's context (0, 10; 11 refused), count (one file's, every file's: no lines), skip (the first 40's
//            last line saying how many more and the skip that reads on, the rest after it, past them all, and across the
//            files in the tabs' order); context, count or skip without find refused
//            REPLACE: edit_file's find: every match in one file (its count, lines, version and the lines changed) and in
//            every file (one write of the draft, the tool's row naming them, Cmd-Z in one tab undoing all three), a
//            netlist's *@ line untouched, regex (new_text as it is: $1 no group; the longest match at the leftmost place),
//            all or none (a pattern past its steps in a later file, 2,001 matches, a named file's expected after the
//            user's edit), the user's typing between the read and the write kept and replaced too, the refusals (no
//            match with the closest line and the lines in another case, find beside old_text, a bad pattern, expected
//            with no name, two lines, no new_text), a replacement in a file the chat's Claude had seen seen, and a
//            new_text outside ASCII held as the editor holds it (one file and every file: the draft, the tab and the
//            version one text, the result saying what changed in each file)
//   SOUND    view_sound through the agent (a program that sounds): its result a PNG of 1120 x 800 and what it shows,
//            the tool's entry with the picture's thumbnail (480 px), the session without the PNG but with the thumbnail;
//            a program that does not compile draws nothing and says why; with a window, a PNG that shades it and words
//            that say the average spectrum and the RMS are over it
//   CHECKS   set_checks: its result measures them at once (one passes, one fails), saying the count and the one that
//            fails alone (the card has both); "Done." while one fails: the next
//            request carries the results as the user's line and the turn goes on, the history valid; a dial set and a
//            run: the run's result ends with the checks, all passing, its dials one line (their declarations as the
//            program's that played), and the turn ends; run_program after a default changed lists the dials, and
//            again says them unchanged in a line; a program with FMinus's -Wswitch warning plays, and run_program says
//            it on one line (clang's note left out, no Notes:); one card a turn with its rows,
//            a note that Claude went on; checks that cannot pass: twice (the first saying it asks once more), then the
//            turn ends ("will not ask again"); a
//            metric that is none refused; a turn that only talks is not sent on, nor one that only lists them, nor one
//            that only sweeps a dial (tune_dials' sweep sets nothing), nor one that only exports the files (write_file's
//            to); the session keeps them (and loads
//            them); clearChecks forgets them (a note),
//            and a turn after it goes on no more
//   CHECKDIALS a check that passes at the defaults fails once the user turns the level (gain) up, and its FAIL line
//            names that dial with its value and default; dials_from snapshot measures the dials as they were when set
//            (the user's move aside), shows so in the card, is saved with its snapshot and loads; defaults measures at
//            the defaults; a word it does not take is refused; a failing check at the defaults sends the turn on with
//            words that say each check takes its own dials (not "the dials as they are now"), and its FAIL line, the
//            user's dial turned up, says the dials as they are do not affect it (no dial named as moved); measure_output,
//            view_sound and trace take the dials as the user has them, or with dials_from defaults at the defaults,
//            the first line saying so, and refuse snapshot; compare's dials defaults puts the dials no side sets at
//            the defaults (the first line saying so; own lays a {dials} side over the user's), and refuses a word it
//            does not take; view_sound's picture through MCP at least 800 px wide
//   CHECKEDIT set_checks without checks lists them (none: says so), numbered, each as set_checks takes it (the
//            label, metric, bound, notes, dials, scenario, dials_from, current too, and snapshot; an effect's without
//            an instrument's settings; numbers as written); a listed check merged back reads the same (one from a
//            snapshot, the user's dial moved since, keeps its own, and the result says so); merge by label (case aside:
//            a new bound), a label added, by index (renamed: the result names the old label and the new), dials_from
//            snapshot on the merged alone; an item's own dials_from standing for the call's, the result saying how
//            each check takes its dials; refused, nothing changed: an index past the list, a mode it does not take,
//            merge without checks, a label none has, a label two share, on remove an index whose check has another
//            label; remove by label, by index (its label, case aside, that check's), the last one clearing them; a
//            check whose dials name a dial the program has not FAILs saying so; a run that renames the dial two checks
//            name (one in its dials, one moving it) names both checks and each FAILs for it, names apart a check from a
//            snapshot that holds it (the new name at its default; it passes), and the program back, they pass
//   WINDOW   the render settings' window through MCP: measure_output's report over it; a window it cannot take refused
//            (to before from, from below 0, to past 310 s, from left out, a key it has not, not an object, under 0.01 s)
//            and the least taken; view_sound's past 20 s refused (a picture's); trace and compare refusing one; a check
//            with one names it on its line and in the card, is saved with it and measures the same once loaded, and a
//            failing one says so; tune_dials takes one
//   LONG     measure_output held 300 s through MCP: its numbers (the level as a 1 s render's), its time printed and
//            bounded; refused in words past the caps: hold_seconds 301, view_sound's 11 (naming the tools that take 300
//            s), tail_seconds 11, a scenario's move at 301 s (tune_dials), compare's picture with one at 11 s, trace's
//            hold 301; at 192 kHz a hold of 200 s or 150 s (past 145 s, the times' cap there) and a window to 160 s (past
//            the 155 s a render holds), and compare's B at b_rate 192000 with a move at 150 s (A at 48 kHz fits); a glide
//            whose at + over ends past the cap (view_sound's 14.5 s, measure_output's 315 s) and an instrument's note
//            whose at + len does (view_sound's 14 s), naming it; a glide and a note that end at 10 s taken (the phrase
//            described over 10.00 s); Claude
//            Desktop's cancel mid-render (the activity counting the seconds first): what it reached, nothing measured,
//            back within 2 s, the next call free (its numbers measured); view_sound cancelled before it began draws
//            nothing and says so, the next free. MISTYPED: hold_seconds, velocity, a dial's value, dials, notes and
//            set_checks' index of the wrong JSON type refused in words; compare's hold_seconds refused; view_sound's
//            from_seconds alone and a close-up backwards refused, both ends taken
//   SPECTRUM measure_output's spectrum through MCP: an octave's, a third's and a semitone's bands in the report (an
//            instrument's levels while held, an effect's noise's gain), a width it does not take refused; every report
//            ending with the metrics, name=value
//   PROFILE  measure_output's profile through MCP, on a trial copy made heavy (a loop of sinf a call): the report's
//            profile line (dsp/Profile.h), before the metrics, with samples where the platform takes them, the main
//            module's process on top; a value that is no boolean refused
//   BASE     an instrument's base_hz (off_order_db's base) through MCP: the report's orders line names it, one under 1
//            Hz, over 20 kHz or not a number refused; a check with one names it on its line, is saved with it and loads
//   TUNE     tune_dials: a level for an RMS (an instrument) or a gain for a gain (an effect): the goal met, the dial
//            set (measured afterwards, it gives the goal); two targets met together only where the start scores less: the
//            dial set where both are met; the editor's files with a dial the program that plays has
//            not: the one it has set, the other named as not set; a goal left out of the search counted in neither the result
//            nor the chat's row; an unknown dial an error result; a sweep of two values, its table, the dial left as it
//            was; a sweep that is no list refused
//   TRIAL    try_edits (ChatScenario.h): measure_output with a passage edited and a file added on a copy says so in
//            its first line and renders it, the editor's files untouched; an edit whose text is not there is an error
//            that names it; a scenario through the agent is in the report, and one that cannot be is refused naming
//            its part; a check that would play the recording is refused
//   COMPARE  compare through the agent: the editor against itself with a trial edit that halves the level shows a
//            gain of 0.5; version:N with no project open says so; dials "current" keeps a {dials} side's own; b_rate
//            96000: the editor at both rates compared by levels, bands and metrics (they agree), the picture with no
//            difference line; a rate under 8000, two rates with one under 40000 and the effect's noise refused, b_rate
//            at A's rate (the effect's noise with it) the ordinary comparison; previous_run: none on a fresh plugin;
//            after the halving edited and run, previous_run against playing a gain of 0.5 (before poll() takes the
//            run and after), and 2 once run back; none after a state is loaded into a new processor
//   TRACE    trace through the agent (dsp/Debug.h): the program that sounds has nothing to find; a trial edit that makes
//            its gain a NaN finds it at the first sample, in a local, the editor untouched; the recording, which there is
//            none of yet, and a find it does not know are errors that say so; with notes, the times and a dial asked for
//            it renders them, the dials as measure_output's
//   EXPORT   the render hash and trace's export through MCP (dsp/Export.h): measure_output's Render hash line the same
//            twice and another with the level (gain) moved, an instrument's trace's the same as measure_output's; view_sound's
//            (an instrument's the same as measure_output's) and compare's (A's and B's alike for the same files); a window
//            past the render's end leaves measure_output's and view_sound's hashes as they were, saying so; an export
//            with fields writes a WAV, a CSV (and the effect's input) into the probe's renders folder (emptied first),
//            named in the result, read back: the WAV's frames, rate and data hashing to the render hash, the CSV's
//            header, its rows (the effect's count the row's sample, the synth's held 1 then 0) and their count as the
//            result says; the CSV inline 32 rows (the first and the last) within its bytes, and `rows` fewer; the same
//            name again numbered ("probe export 2"), the first files untouched, and "probe pair" after "probe pair
//            input" never touching that one's WAV (the effect's "probe pair 2", whose input would be it); 24-bit reads
//            as 24 bits; a bad wav word, a list with it, a render of the recording, a string of 200,000 brackets and one
//            of 15,000 members and then 1.5 million brackets refused, export "false" (a JSON string) off, and nothing
//            written for them; a trace with export cancelled as it renders writes nothing; one onto a full disk
//            (DiskFaults.h: the WAV's last bytes cut short) says so and leaves no file
//   PLANNER  a planning model (setPlanner): none at first, one the models do not list refused; chosen, a message's
//            first request goes to it (its model, tool_choice none, the tools defined, no thinking block in its
//            history, the brief after the user's words), its plan streams into a plan entry, and the builder's first
//            request (its own model) has the plan after the user's words, the history valid; the builder's ask_planner
//            goes to the planner (the question and its context after the history before the reply that asks) and its
//            answer is the tool's result (a second plan entry, an answer); the footer counts the planner's tokens; the
//            session keeps the plan entries; a planner that fails (a 400) leaves the turn to the builder with a note;
//            one stopped as its plan streams: the plan read so far kept on its card (not in the history), "Stopped.",
//            nothing sent to the builder; with no planner, ask_planner is refused
//   ASK      ask_user: a reply with text, get_status, a question of two parts (one choice, several) and a second
//            ask_user: the turn waits (asking, not busy) with the question's entry open, the other calls' results in
//            the history and the second ask refused; the session saved meanwhile opens with it still waiting. The
//            answer (labels) goes in the next request after the other results, as its tool result, and the turn goes
//            on; the entry keeps the answers. A question answered by a message instead: its result says so and the
//            words follow in the same message. A question of one option is refused in its result and asks nothing.
//            Its limits count characters (a label and a question in kana within them taken), a header cut whole
//   PICTURES pictures for a message (attach): a PNG with transparency goes as its own bytes, a JPEG of 2400 x 1200 is
//            scaled to 1568 x 784, each with a thumbnail (at most 320 px); a text file and a file that is not a picture
//            are refused with a note; on macOS a TIFF reads (ImageIO) and a photo stored on its side reads upright,
//            elsewhere a TIFF is refused, its note naming the formats read there (PNG, JPEG or GIF); a PNG, a JPEG and
//            a GIF of a few hundred bytes whose headers say 20,000 x 6,000 pixels refused by that size, none decoded;
//            read as the decoders read them, a GIF whose graphic control extension begins with a block of 0 (a 1 x 1
//            descriptor's bytes in the blocks after it, 65,535 x 65,535 after those) and a JPEG whose APP0 says a
//            length of 0 refused, none decoded, while a GIF with a graphic control extension and a JPEG with an APP1
//            are taken; a picture of 4000 x 3000 taken (scaled to 1568 x 1176); off
//            macOS, small JPEGs and GIFs of each kind (common/PictureFiles.h) read as JUCE's loaders read them, pixel for
//            pixel, and opened when their end is missing, about a thousand damaged ones (a byte changed, or cut) read or
//            refused, each the same twice, and a progressive JPEG of 600 scans refused;
//            detach takes one back; the message's pictures go before its words as base64
//            image blocks, the entry shows them and the box empties; a message sent while its pictures are still read
//            shows at once and goes with them all once they are in (one that is no picture refused on the way), the box
//            empty; a Stop while it waits sends nothing; a message of pictures alone goes, and one whose only picture is
//            refused does not, the next message then carrying the plugin's state; a message takes
//            six; a new chat drops the attached; the session keeps each picture's thumbnail, which loads back (a sound's
//            480 px too), and one whose header says more than 1024 px a side is not decoded
//   WEB      web search: off at first, no web tools; on (with the key), the request has web_search and web_fetch
//            (20260209, five uses each, a fetch's text capped, its citations on) and the history's thinking goes (the
//            tools changed); a reply that searches and fetches: what Claude searched and read as rows, the answer with
//            its sources under it, the footer's search count, and the API's blocks back in the history as they came
//            (the query, the encrypted results, the citations); a reply paused (pause_turn) goes back as it is, with
//            no message after it, and the turn goes on; a 400 that names allowed_callers: the tools again, called
//            directly; a 400 for an organisation without web search: the turn goes on without it, a note, the switch
//            off. A search left without its result (a pause that was stopped or that failed, a reply cut off in it, one
//            beside a question or a tool the user stopped, one inside a code call that never ended) goes from the history
//            once words follow it, whatever hangs on it with it; one with tool results alone after it stays, its result
//            in the next reply, and a summary's state waits for that result, but not in a request without the web tools
//            (turned off before a question's answer, or turned away in the turn); the container a reply names goes with
//            the turn's later requests, not the next turn's
//   LIBRARY  add_library_file: the library's file as a tab of the editor, its text in the result (and seen: the next
//            state names it without its text), a what Claude did entry; a name the library has not is an error
//            result naming its files; the same file again is there already, not added twice
//   BROKEN   a stream cut short (no message_stop) is asked again; what it showed is taken back, and the answer appears
//            once; one stopped in the wait before asking again: the history keeps none of what was taken back
//   COMPACT  a compaction block: a note, the usage counts the compaction; the next request starts at the block, in its
//            assistant message (what came before is dropped), and sends the files' text again with the next message;
//            in the middle of a turn (an answer with tool calls), the next request starts at the block too, every tool
//            result answers a call of the message before it (the API refused a result whose call the summary took:
//            "unexpected tool_use_id"), and the files go with the results; a session saved with that broken history
//            is repaired when it loads, and works; a Stop after a compaction block started and before its summary came
//            keeps the history as it was (no block without a summary in it or in the next request), and a chat kept
//            cut at such a block by an earlier build loads without it, its next request valid
//   WORDS    a model that takes no compaction after a summary: its request has the summary in words after a user's line,
//            no compaction block, edit or beta, and none of the thinking bound to the block; what follows, on a model
//            that takes it too, is append-only
//   LOOP     a scripted API that summarizes on every request: on a model that reads a million, a request right after
//            a summary that carries most of the trigger raises the conversation's trigger (the next request's shows
//            it), kept with the chat and opened again with it; the turn's third summary ends it with a note; on one that
//            reads 200,000 nothing can raise it, and two requests in a row that summarize end the turn with the note
//            (what fills the room, in numbers, and what helps), the history whole and the next message valid
//   PAUSE    a summary pauses (pause_after_compaction): the next request starts at the block, then one message with the
//            user's own message again (its picture too) and the state with every file whole, each once; after tool
//            results, a line in their place; the next tool results carry no second state; kept and opened again, the
//            next request is valid and the files go once; a pause with no summary, or a refusal with none, keeps the
//            messages and goes again as it was, the edit and its beta kept; two in a row end the turn after two
//            requests with a note, the next turn valid and asking again; the instructions ask for text alone; a turn the
//            summaries' bound ends after a pause keeps that message, which the next one joins, the files once; with
//            web search, a request with two summaries starts the history at the last
//   EMPTY    a reply with nothing to keep (no block, white space alone, thinking alone) goes into the history with
//            "(no answer)" after what it has (its thinking as it came), and the chat shows "(no answer)"; the next
//            request has no empty message and no blank text; thinking alone cut off at max_tokens goes back as it came,
//            with no "(no answer)", and the turn goes on; blank text beside a tool call goes, the thinking and the call
//            exactly as they came and the call answered; a reply paused with nothing in it keeps nothing (the request
//            goes again as it was); a chat kept with an empty and a blank reply, or with blank text beside a tool
//            call, is mended when it loads (the call and its result untouched)
//   PROMPT   the session holds the system prompt's and tools' hash; a session saved without it (or with another)
//            loses its thinking blocks when it loads (a reply of thinking alone keeps a line), one saved with it keeps
//            them
//   STOP     a stalled stream: stop() ends the turn at once; the history ends with Claude's text so far
//   BUSY     a call of Claude Desktop's that takes the chat while send() joins the last turn (between its two looks):
//            the message is not taken (send says so: the box keeps it; no entry, no request), the chat stays busy with
//            the call, and idle after it; sent again, it carries the plugin's state, the text of a file never sent in it
//   STATE    the conversation is in the session: a second processor loading the first's state has the same entries
//            and the same history; a tool's row carries its outcome (a run that did not compile failed, a file named
//            errors.fm written not), kept too
//   OLD      what a build from before 2026-10-28 kept of a sign-in to a server (account-token.bin; chat.json's
//            "account" and "use", the account chosen), the key stored too: a processor made then deletes the token's
//            file and the two fields, keeps the choice, and the chat uses the key; a session saved by such a build (a
//            note of the sign-in, a turn through it) loads as any other, and the next turn goes to api.anthropic.com
//            with the key and no other credential (the models too), the history valid; the key removed, a message
//            asks for the key (and for nothing else) and sends nothing
//   SILENT   a program that stopped with none before it to go back to (a loop past its budget): the state a message
//            carries says nothing plays, never that the editor's files do
//   MODELS   /v1/models gave no list (a Stop while it was asked, a 529, no connection, a 200 cut short): the turn goes with the
//            built-in values and the next turn asks again; once listed, the model's own max_tokens, level and
//            compaction go and it is not asked again; a turn of several requests asks once
//   CHOICES  chat.json that cannot be read (DiskFaults.h) while the agent begins, and can afterwards: a level picked
//            then changes that level alone, the model, web search and the planner kept there in use from then on and still
//            in the file, the chat saying so; one picked while the file is held stands here, is said not kept, once, leaves
//            the file as it was and is kept with the session's next save, the rest of the file with it; with nothing
//            picked the processor's poll takes them; and the message of an agent that could not read the provider goes to
//            the provider kept there, never to Anthropic; with the file held throughout, the first message is not taken
//            and nothing is sent, the chat saying why, nor by the same press's repeats (a double-click, a held Return:
//            kSamePress), and the same one sent again after that goes to Anthropic (a question's answer too, the question
//            open meanwhile); once the file opens the chat goes to the provider kept in it, its note naming the provider
//            and the server; Anthropic picked again after another provider, and options picked back to what an agent
//            begins with, while the file is held, stand once it opens, here and in the file
//   NEW      newChat forgets the conversation
#include "DiskFaults.h"
#include "PictureFiles.h"
#include "Pictures.h"
#include "Probe.h"

#include "FakeClaude.h"

#include "editor/Panel.h"
#include "editor/Picture.h"
#include "editor/SchematicView.h"
#include "plugin/ChatAgent.h"
#include "plugin/ChatImages.h"
#include "plugin/ChatStore.h"
#include "plugin/ClaudeApi.h"
#include "plugin/FileReplace.h"
#include "plugin/Processor.h"

#include "dsp/Export.h"
#include "dsp/Measure.h"
#include "dsp/Profile.h"
#include "dsp/Regex.h"
#include "fminus/CirDoc.h"
#include "fminus/Failure.h"

#include "Library.h"
#include "Product.h"

#include <funkgui/panel/HeadlessGuiScope.h>
#include <funkgui/panel/HeadlessHost.h>
#include <funkgui/widgets/TextEditor.h>

#include <juce_graphics/juce_graphics.h>

#if defined(__APPLE__)
    #include <CoreFoundation/CoreFoundation.h>
    #include <CoreGraphics/CoreGraphics.h>
    #include <ImageIO/ImageIO.h>
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace pg = playground;
namespace claude = playground::claude;
namespace cir = playground::cir;

namespace
{
    // A program with one dial, "level", from 0 to 2.
    std::string levelProgram()
    {
        const std::string param = "    param float level [[fminus::range(0, 2)]] [[fminus::default(1)]];\n";
        if constexpr (pg::product::kIsInstrument)
            return "module Voice\n{\n" + param +
                   "    void start(float n, float v) {}\n"
                   "    bool process(float* restrict left, float* restrict right, int n) { return false; }\n};\n";
        else
            return "module Effect\n{\n" + param +
                   "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                   "        for (int i = 0; i < n; ++i)\n        {\n"
                   "            left[i] *= level[i];\n            right[i] *= level[i];\n        }\n    }\n};\n";
    }

    // A program whose fields tell the time (view_panel's at): Shared's clock and the main module's t, the seconds its
    // instance has played (an instrument's from its note), and g, its gain dial as the last call saw it; a panel of
    // readouts of them, a scope of t, and a meter of the output.
    pg::Sources clockProgram()
    {
        const std::string shared = "module Shared\n{\n    float clock;\n};\n\n";
        const std::string fields = "    Shared* shared;\n"
                                   "    param float gain [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n"
                                   "    float inv, t, g, ph, step;\n"
                                   "    void init(float rate) { inv = 1.0f / rate; step = 220.0f * inv; }\n";
        const std::string tell = "        t += n * inv;\n        shared->clock = t;\n        g = gain[n - 1];\n";
        const std::string main =
            pg::product::kIsInstrument
                ? "module Voice\n{\n" + fields + "    void start(float note, float v) { t = 0; }\n"
                  "    bool process(float* restrict left, float* restrict right, int n)\n    {\n"
                  "        for (int i = 0; i < n; ++i)\n        {\n"
                  "            const float out = 0.25f * gain[i] * sinf(6.28318531f * ph);\n"
                  "            ph += step;\n            if (ph >= 1) ph -= 1;\n"
                  "            left[i] += out;\n            right[i] += out;\n        }\n" + tell + "        return true;\n    }\n};\n"
                : "module Effect\n{\n" + fields +
                  "    void process(float* restrict left, float* restrict right, int n)\n    {\n"
                  "        for (int i = 0; i < n; ++i)\n        {\n"
                  "            left[i] *= gain[i];\n            right[i] *= gain[i];\n        }\n" + tell + "    }\n};\n";
        const std::string gui = "row gap=10 {\n"
                                "    section \"STATE\" {\n"
                                "        knob gain\n"
                                "        number t label=\"T\" decimals=3\n"
                                "        number shared->clock label=\"CLOCK\" decimals=3\n"
                                "        number g label=\"G\" decimals=2\n"
                                "        scope t label=\"TRACE\" min=0 max=4\n"
                                "        meter out label=\"OUT\"\n"
                                "    }\n"
                                "}\n";
        return { { pg::kProgramName, shared + main }, { "panel.gui", gui } };
    }

    // A program that sounds, with a dial to fix: an instrument's sine with its level (dB) and a release (s, 60 dB); an
    // effect's gain (dB).
    std::string soundProgram()
    {
        if constexpr (pg::product::kIsInstrument)
            return R"(module Voice
{
    param float level [[fminus::range(-40, 0)]] [[fminus::default(-20)]];
    param float release [[fminus::range(0.01, 3)]] [[fminus::default(0.5)]];
    float rate, ph, step, env;
    bool held;
    void init(float r) { rate = r; }
    void start(float note, float v) { step = 440 * expf(0.0577622650f * (note - 69)) / rate; held = true; env = 1; }
    void stop() { held = false; }
    bool process(float* restrict left, float* restrict right, int n)
    {
        const float g = expf(0.115129255f * level[0]);
        const float fall = expf(-6.90775528f / (release[0] * rate));
        for (int i = 0; i < n; ++i)
        {
            if (!held) env *= fall;
            const float out = g * env * sinf(6.28318531f * ph);
            ph += step;
            if (ph >= 1) ph -= 1;
            left[i] += out;
            right[i] += out;
        }
        return held || env > 0.00001f;
    }
};
)";
        else
            return R"(module Effect
{
    param float gain [[fminus::range(-24, 24)]] [[fminus::default(0)]];
    void process(float* restrict left, float* restrict right, int n)
    {
        const float g = expf(0.115129255f * gain[0]);
        for (int i = 0; i < n; ++i)
        {
            left[i] *= g;
            right[i] *= g;
        }
    }
};
)";
    }

    std::string str(const juce::var& v, const char* key) { return v.getProperty(key, "").toString().toStdString(); }

    juce::Array<juce::var> arr(const juce::var& v)
    {
        if (const auto* a = v.getArray())
            return *a;
        return {};
    }

#if defined(__APPLE__)
    // A w x h picture written by ImageIO as `uti` ("public.tiff", "public.jpeg"), with an EXIF orientation (1 upright).
    bool writeSystemPicture(const std::string& path, const char* uti, int w, int h, int orientation)
    {
        std::vector<uint8_t> px(static_cast<std::size_t>(w * h * 4));
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                uint8_t* p = px.data() + (static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 4u;
                p[0] = static_cast<uint8_t>(x * 255 / w);
                p[1] = static_cast<uint8_t>(y * 255 / h);
                p[2] = 128;
                p[3] = 255;
            }
        CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef ctx = CGBitmapContextCreate(px.data(), static_cast<size_t>(w), static_cast<size_t>(h), 8,
                                                 static_cast<size_t>(w * 4), cs, static_cast<uint32_t>(kCGImageAlphaNoneSkipLast));
        CGColorSpaceRelease(cs);
        if (ctx == nullptr)
            return false;
        CGImageRef img = CGBitmapContextCreateImage(ctx);
        CGContextRelease(ctx);
        CFStringRef p = CFStringCreateWithCString(nullptr, path.c_str(), kCFStringEncodingUTF8);
        CFURLRef url = CFURLCreateWithFileSystemPath(nullptr, p, kCFURLPOSIXPathStyle, false);
        CFRelease(p);
        CFStringRef type = CFStringCreateWithCString(nullptr, uti, kCFStringEncodingUTF8);
        CGImageDestinationRef dst = CGImageDestinationCreateWithURL(url, type, 1, nullptr);
        CFRelease(type);
        CFRelease(url);
        bool ok = false;
        if (dst != nullptr && img != nullptr)
        {
            CFNumberRef o = CFNumberCreate(nullptr, kCFNumberIntType, &orientation);
            const void* keys[] = { kCGImagePropertyOrientation };
            const void* values[] = { o };
            CFDictionaryRef props = CFDictionaryCreate(nullptr, keys, values, 1, &kCFTypeDictionaryKeyCallBacks,
                                                       &kCFTypeDictionaryValueCallBacks);
            CGImageDestinationAddImage(dst, img, props);
            ok = CGImageDestinationFinalize(dst);
            CFRelease(props);
            CFRelease(o);
        }
        if (dst != nullptr)
            CFRelease(dst);
        if (img != nullptr)
            CGImageRelease(img);
        return ok;
    }
#else
    // A w x h baseline TIFF (little-endian, uncompressed 8-bit RGB, one strip), written by hand: no system writer here.
    std::vector<uint8_t> tiffOf(int w, int h)
    {
        std::vector<uint8_t> b = { 'I', 'I', 42, 0, 8, 0, 0, 0 };
        const auto u16 = [&](uint32_t v) {
            b.push_back(static_cast<uint8_t>(v));
            b.push_back(static_cast<uint8_t>(v >> 8));
        };
        const auto u32 = [&](uint32_t v) {
            u16(v & 0xFFFFu);
            u16(v >> 16);
        };
        constexpr uint32_t kEntries = 9, kBits = 8 + 2 + kEntries * 12 + 4, kPixels = kBits + 6;
        const uint32_t bytes = static_cast<uint32_t>(w * h * 3);
        const auto entry = [&](uint32_t tag, uint32_t type, uint32_t count, uint32_t value) {
            u16(tag);
            u16(type);
            u32(count);
            if (type == 3 && count == 1)
            {
                u16(value);                                  // a SHORT sits left-justified in the value's 4 bytes
                u16(0);
            }
            else
                u32(value);
        };
        u16(kEntries);
        entry(256, 4, 1, static_cast<uint32_t>(w));          // ImageWidth
        entry(257, 4, 1, static_cast<uint32_t>(h));          // ImageLength
        entry(258, 3, 3, kBits);                             // BitsPerSample: 8, 8, 8 (at kBits)
        entry(259, 3, 1, 1);                                 // Compression: none
        entry(262, 3, 1, 2);                                 // PhotometricInterpretation: RGB
        entry(273, 4, 1, kPixels);                           // StripOffsets
        entry(277, 3, 1, 3);                                 // SamplesPerPixel
        entry(278, 4, 1, static_cast<uint32_t>(h));          // RowsPerStrip
        entry(279, 4, 1, bytes);                             // StripByteCounts
        u32(0);                                              // no further IFD
        u16(8);
        u16(8);
        u16(8);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                b.push_back(static_cast<uint8_t>(x * 255 / w));
                b.push_back(static_cast<uint8_t>(y * 255 / h));
                b.push_back(128);
            }
        return b;
    }
#endif

    juce::Array<juce::var> messagesOf(const std::string& body) { return arr(claude::parseJson(body).getProperty("messages", {})); }

    // A history the API takes: the roles alternate, from the user's, or from an assistant message that starts with a
    // compaction block (where a history starts after a summary); and every tool result answers a tool call of the
    // message before it.
    bool alternates(const juce::Array<juce::var>& messages)
    {
        const juce::Array<juce::var> first = arr(messages.isEmpty() ? juce::var() : messages[0].getProperty("content", {}));
        const bool summary = !messages.isEmpty() && str(messages[0], "role") == "assistant" && !first.isEmpty()
                          && str(first[0], "type") == "compaction";
        for (int i = 0; i < messages.size(); ++i)
        {
            if (str(messages[i], "role") != ((i % 2 == 0) != summary ? "user" : "assistant"))
                return false;
            std::vector<std::string> calls;
            for (const auto& b : arr(i > 0 ? messages[i - 1].getProperty("content", {}) : juce::var()))
                if (str(b, "type") == "tool_use")
                    calls.push_back(str(b, "id"));
            for (const auto& b : arr(messages[i].getProperty("content", {})))
                if (str(b, "type") == "tool_result"
                    && std::find(calls.begin(), calls.end(), str(b, "tool_use_id")) == calls.end())
                    return false;
        }
        return true;
    }

    // No server tool's call without its result (in its message or a later one) has anything but tool results after it:
    // the API refuses the request.
    bool serverCallsSettled(const juce::Array<juce::var>& messages)
    {
        std::vector<std::string> open;
        for (const auto& m : messages)
            for (const auto& b : arr(m.getProperty("content", {})))
            {
                const std::string type = str(b, "type");
                if (type == "server_tool_use")
                    open.push_back(str(b, "id"));
                else if (type != "tool_result" && type.find("_tool_result") != std::string::npos)
                    open.erase(std::remove(open.begin(), open.end(), str(b, "tool_use_id")), open.end());
                else if (str(m, "role") == "user" && type != "tool_result" && !open.empty())
                    return false;
            }
        return true;
    }

    // Whether a message's content has a text block with `part` in it.
    bool says(const juce::var& message, const std::string& part)
    {
        for (const auto& b : arr(message.getProperty("content", {})))
            if (str(b, "type") == "text" && str(b, "text").find(part) != std::string::npos)
                return true;
        return false;
    }

    // Every message has content the API takes: some content, and no text block that is empty or blank.
    bool filled(const juce::Array<juce::var>& messages)
    {
        for (const auto& m : messages)
        {
            const juce::var content = m.getProperty("content", {});
            if (content.isString())
            {
                if (content.toString().trim().isEmpty())
                    return false;
                continue;
            }
            const juce::Array<juce::var> blocks = arr(content);
            if (blocks.isEmpty())
                return false;
            for (const auto& b : blocks)
                if (str(b, "type") == "text" && juce::String(str(b, "text")).trim().isEmpty())
                    return false;
        }
        return true;
    }

    // A compaction block whose summary never arrived, anywhere in the messages.
    bool summaryless(const juce::Array<juce::var>& messages)
    {
        for (const auto& m : messages)
            for (const auto& b : arr(m.getProperty("content", {})))
                if (str(b, "type") == "compaction" && str(b, "content").empty())
                    return true;
        return false;
    }

    // `later` begins with every message of `earlier`, unchanged.
    bool extends(const juce::Array<juce::var>& later, const juce::Array<juce::var>& earlier)
    {
        if (later.size() <= earlier.size())
            return false;
        for (int i = 0; i < earlier.size(); ++i)
            if (claude::toJson(later[i]) != claude::toJson(earlier[i]))
                return false;
        return true;
    }

    std::string lastText(const pg::ChatState& s, pg::ChatEntry::Kind kind)
    {
        for (auto it = s.entries.rbegin(); it != s.entries.rend(); ++it)
            if (it->kind == kind)
                return it->text;
        return {};
    }

    bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

    // The conversation, a line an entry, for the log.
    void print(const char* what, const pg::ChatState& s)
    {
        static const char* const names[] = { "user", "assistant", "thinking", "tool", "error", "note", "question", "checks" };
        std::printf("%s:\n", what);
        for (const pg::ChatEntry& e : s.entries)
            std::printf("  %-9s %s\n", names[static_cast<int>(e.kind)], e.text.substr(0, 110).c_str());
    }

    juce::var input(std::initializer_list<std::pair<const char*, juce::var>> fields) { return claude::object(fields); }

    // An MCP result's text blocks, joined (a hint of what the user changed comes first, a block of its own).
    std::string allText(const pg::ChatAgent::McpResult& r)
    {
        std::string out;
        for (const juce::var& b : arr(r.content))
            if (str(b, "type") == "text")
                out += (out.empty() ? "" : "\n") + str(b, "text");
        return out;
    }

    // The tool's own text of an MCP result: its text blocks but the hint of what the user changed.
    std::string toolText(const pg::ChatAgent::McpResult& r)
    {
        std::string out;
        for (const juce::var& b : arr(r.content))
            if (str(b, "type") == "text" && str(b, "text").find("since the last MCP call here") == std::string::npos)
                out += (out.empty() ? "" : "\n") + str(b, "text");
        return out;
    }

    // The version a read or a write gave ("notes.fm: 12 lines, version 1a2b3c4d."), "" when it says none.
    std::string versionIn(const std::string& said)
    {
        const std::size_t at = said.find("version ");
        return at == std::string::npos || at + 16 > said.size() ? std::string() : said.substr(at + 8, 8);
    }
}

PROBE(plugin, chat)
{
    const funkgui::HeadlessGuiScope gui;
    const juce::File keys = juce::File(juce::String(probe::outPath("chat-keys")));
    keys.deleteRecursively();
    pg::chatstore::setDirectoryForTests(keys);

    // ---- PARSE ---------------------------------------------------------------------------------------------------------
    {
        fake::Sse sse;
        sse.start("claude-opus-5-5", 1200, 300, 40)
            .thinking("Plan: a gain stage.", "sig-abc")
            .text("Hello there, a gain.")
            .tool("toolu_1", "write_file", input({ { "name", "program.fm" }, { "content", "x\ny" } }))
            .ping()
            .end("tool_use", 77);
        using Events = std::vector<std::pair<std::string, std::string>>;
        const auto collect = [](const std::string& stream, std::size_t chunk) {
            Events out;
            claude::SseParser p;
            for (std::size_t at = 0; at < stream.size(); at += chunk)
                p.feed(std::string_view(stream).substr(at, chunk),
                       [&](const std::string& e, const std::string& d) { out.emplace_back(e, d); });
            return out;
        };
        const Events whole = collect(sse.str(), sse.str().size());
        int same = 0;
        for (std::size_t n = 1; n <= 64; ++n)
            same += collect(sse.str(), n) == whole ? 1 : 0;
        int64_t sent = 0;
        for (std::size_t at = sse.str().find("event: "); at != std::string::npos; at = sse.str().find("event: ", at + 1))
            ++sent;
        P.eq("parse.events", static_cast<int64_t>(whole.size()), sent);
        P.eq("parse.cut_anywhere", same, 64);

        std::string texts, thoughts;
        std::vector<std::string> tools;
        claude::MessageBuilder::Callbacks cb;
        cb.text = [&](std::string_view t) { texts += t; };
        cb.thinking = [&](std::string_view t) { thoughts += t; };
        cb.toolStart = [&](const std::string& name) { tools.push_back(name); };
        claude::MessageBuilder b(cb);
        for (const auto& [e, d] : whole)
            b.event(e, d);
        const juce::Array<juce::var> content = arr(b.content());
        P.eq("parse.blocks", content.size(), 3);
        P.eq("parse.thinking", content.size() == 3 && str(content[0], "type") == "thinking"
                                       && str(content[0], "thinking") == "Plan: a gain stage."
                                       && str(content[0], "signature") == "sig-abc" ? 1 : 0, 1);
        P.eq("parse.text", content.size() == 3 && str(content[1], "text") == "Hello there, a gain." ? 1 : 0, 1);
        const juce::var use = content.size() == 3 ? content[2] : juce::var();
        P.eq("parse.tool_use", str(use, "type") == "tool_use" && str(use, "id") == "toolu_1" && str(use, "name") == "write_file"
                                   && str(use.getProperty("input", {}), "content") == "x\ny" ? 1 : 0, 1);
        P.eq("parse.stop_reason", b.stopReason() == "tool_use" ? 1 : 0, 1);
        P.eq("parse.finished", b.finished() ? 1 : 0, 1);
        P.eq("parse.usage_in", b.usage().input, 1200);
        P.eq("parse.usage_cached", b.usage().cacheRead, 300);
        P.eq("parse.usage_out", b.usage().output, 77);
        P.eq("parse.text_callbacks", texts == "Hello there, a gain." ? 1 : 0, 1);
        P.eq("parse.thinking_callbacks", thoughts == "Plan: a gain stage." ? 1 : 0, 1);
        P.eq("parse.tool_callback", tools.size() == 1 && tools[0] == "write_file" ? 1 : 0, 1);

        claude::MessageBuilder bad;
        fake::Sse broken;
        broken.start().toolUse("toolu_x", "run_program", "{\"a\": ").end("tool_use");
        claude::SseParser p;
        p.feed(broken.str(), [&](const std::string& e, const std::string& d) { bad.event(e, d); });
        P.eq("parse.invalid_listed", bad.invalidToolInputs().size() == 1 && bad.invalidToolInputs()[0].first == "toolu_x"
                                         && bad.invalidToolInputs()[0].second == "{\"a\": " ? 1 : 0, 1);
        // What JUCE's parser would let pass: text after the object, an escape JSON lacks. JSON's own escapes, and \', pass.
        const auto listed = [](const std::string& raw) {
            claude::MessageBuilder m;
            fake::Sse s;
            s.start().toolUse("toolu_y", "edit_file", raw).end("tool_use");
            claude::SseParser sp;
            sp.feed(s.str(), [&](const std::string& e, const std::string& d) { m.event(e, d); });
            return m.invalidToolInputs().size();
        };
        int refused = 0, taken = 0;
        for (const char* raw : { "{\"find\": \"a\"} trailing", "{\"find\": \"a\"}{\"find\": \"b\"}", "{\"find\": \"a\\.b\"}", "{\"find\": \"\\u12\"}",
                                 "[{\"find\": \"a\"}]", "{\"find\": \"a}" })
            refused += listed(raw) == 1 ? 1 : 0;
        for (const char* raw : { " {\"find\": \"a\\\\.b }\", \"edits\": [{\"x\": \"[\"}]}\n", "{\"t\": \"\\\"\\/\\b\\f\\n\\r\\t\\u00b5\"}", "{\"t\": \"it\\'s\"}",
                                 "{}" })
            taken += listed(raw) == 0 ? 1 : 0;
        P.eq("parse.not_one_object_listed", refused, 6);
        P.eq("parse.one_object_taken", taken, 4);
        // What JSON allows and JUCE's parser refuses: an escaped NUL, half a surrogate pair (a pair cut in two events).
        {
            claude::MessageBuilder m;
            const auto delta = [&](int i, const std::string& d) {
                m.event("content_block_delta", "{\"type\":\"content_block_delta\",\"index\":" + std::to_string(i) + ",\"delta\":" + d + "}");
            };
            m.event("content_block_start", "{\"index\":0,\"content_block\":{\"type\":\"text\",\"text\":\"\"}}");
            for (const char* t : { "one ", "two \\ud83d", "\\ude00 three ", "four\\u0000 five ", "\\uD83D\\uDE00 \\\\ud83d six" })
                delta(0, "{\"type\":\"text_delta\",\"text\":\"" + std::string(t) + "\"}");
            m.event("content_block_stop", "{\"index\":0}");
            m.event("content_block_start", "{\"index\":1,\"content_block\":{\"type\":\"tool_use\",\"id\":\"toolu_e\",\"name\":\"write_file\",\"input\":{}}}");
            delta(1, R"({"type":"input_json_delta","partial_json":"{\"name\":\"a.fm\",\"content\":\"// a\\u0000b \\ud83d c\"}"})");
            m.event("content_block_stop", "{\"index\":1}");
            const juce::Array<juce::var> made = arr(m.content());
            const std::string words = made.isEmpty() ? std::string() : str(made[0], "text");
            std::printf("INFO     parse: %s\n", words.c_str());
            P.eq("parse.escapes_keep_words", words == "one two \xEF\xBF\xBD\xEF\xBF\xBD three four\xEF\xBF\xBD five \xF0\x9F\x98\x80 \\ud83d six" ? 1 : 0, 1);
            P.eq("parse.escapes_in_input", made.size() == 2 && m.invalidToolInputs().empty()
                                               && str(made[1].getProperty("input", {}), "content") == "// a\xEF\xBF\xBD" "b \xEF\xBF\xBD c" ? 1 : 0, 1);
            P.eq("parse.escapes_all_read", m.unread(), 0);
            m.event("", "ping");
            m.event("", "{\"index\":0,\"delta\":{\"text\":\"gone\"}");
            P.eq("parse.no_json_counted", m.unread(), 1);
        }
        // A compaction block, and a usage with its iterations.
        std::size_t summarised = 0;
        claude::MessageBuilder::Callbacks ccb;
        ccb.compaction = [&](std::size_t n) { summarised = n; };
        claude::MessageBuilder comp(ccb);
        fake::Sse compacted;
        compacted.start().compaction("The story so far.").text("Go on.").endCompacted(160000, 2500, 3000, 120);
        claude::SseParser cp;
        cp.feed(compacted.str(), [&](const std::string& e, const std::string& d) { comp.event(e, d); });
        const juce::Array<juce::var> cc = arr(comp.content());
        P.eq("parse.compaction_block", cc.size() == 2 && str(cc[0], "type") == "compaction"
                                           && str(cc[0], "content") == "The story so far." ? 1 : 0, 1);
        P.eq("parse.compaction_callback", static_cast<int64_t>(summarised), 17);
        P.eq("parse.compaction_usage", comp.usage().input == 163000 && comp.usage().output == 2620
                                           && comp.usage().compactions == 1 ? 1 : 0, 1);

        const juce::Array<juce::var> badContent = arr(bad.content());
        const auto* in = badContent.isEmpty() ? nullptr : badContent[0].getProperty("input", {}).getDynamicObject();
        P.eq("parse.invalid_input_empty", in != nullptr && in->getProperties().size() == 0 ? 1 : 0, 1);
    }

    pg::Processor processor;
    pg::ChatAgent& agent = processor.chatAgent();
    auto script = std::make_shared<fake::Script>();
    script->models = fake::modelsBody({ { "claude-opus-5-5", "Claude Opus 5.5", true, { "low", "medium", "high", "xhigh", "max" } },
                                        { "claude-sonnet-5-5", "Claude Sonnet 5.5", true, { "low", "medium", "high", "xhigh" } },
                                        { "claude-haiku-5-5", "Claude Haiku 5.5", true, { "low", "medium", "high" }, 64000, false },
                                        { "claude-old-4", "Claude Old 4", false, {} } });
    agent.setTransport(std::make_unique<fake::Transport>(script));

    // ---- NOKEY ---------------------------------------------------------------------------------------------------------
    {
        P.eq("nokey.state", agent.chatState().hasKey ? 1 : 0, 0);
        agent.send("hello");
        agent.waitIdle();
        const pg::ChatState s = agent.chatState();
        P.eq("nokey.asks_for_key", has(lastText(s, pg::ChatEntry::Kind::error), "API key") ? 1 : 0, 1);
        P.eq("nokey.key_only", has(lastText(s, pg::ChatEntry::Kind::error), "ign in") ? 1 : 0, 0);
        P.eq("nokey.nothing_sent", static_cast<int64_t>(script->paths.size()), 0);
        P.eq("nokey.idle", s.busy ? 1 : 0, 0);
        agent.newChat();
    }

    // ---- TURN ----------------------------------------------------------------------------------------------------------
    std::string why;
    P.eq("turn.key_saved", agent.saveKey(fake::fakeKey(), why) ? 1 : 0, 1);
    const std::string program = levelProgram();
    script->add(fake::Response::ok(fake::Sse()
                                       .start("claude-opus-5-5", 5000, 0, 4800)
                                       .thinking("A level control: one dial.", "sig-1")
                                       .text("Writing it now.")
                                       .tool("toolu_1", "write_file", input({ { "name", "program.fm" },
                                                                              { "content", juce::String(program) } }))
                                       .tool("toolu_2", "run_program", input({}))
                                       .end("tool_use")));
    script->add(fake::Response::ok(fake::Sse().start("claude-opus-5-5", 5600, 4800).tool("toolu_3", "set_dial",
                                                                                         input({ { "name", "level" }, { "value", 1.5 } }))
                                       .end("tool_use")));
    script->add(fake::Response::ok(fake::Sse().start("claude-opus-5-5", 5800, 5600).text("Done: a level control, at 1.5.").end()));
    agent.send("make a level control");
    agent.waitIdle();
    processor.settle();
    {
        const pg::ChatState s = agent.chatState();
        print("turn", s);
        const pg::Draft d = processor.editorPort().draft();
        P.eq("turn.requests", script->postCount(), 3);
        P.eq("turn.models_fetched", !script->paths.empty() && script->paths[0] == "GET /v1/models?limit=100" ? 1 : 0, 1);
        P.eq("turn.draft_written", !d.files.empty() && d.files[0].text == program ? 1 : 0, 1);
        P.eq("turn.plays", processor.editorPort().running() == d.files ? 1 : 0, 1);
        P.eq("turn.dial_named", std::string(processor.control(0).name) == "level" ? 1 : 0, 1);
        P.near("turn.dial_value", processor.getParameters()[0]->getValue(), 0.75, 1e-4);
        std::vector<pg::ChatEntry::Kind> kinds;
        for (const pg::ChatEntry& e : s.entries)
            kinds.push_back(e.kind);
        using K = pg::ChatEntry::Kind;
        const std::vector<K> want{ K::note, K::user, K::thinking, K::assistant, K::tool, K::tool, K::tool, K::assistant };
        P.eq("turn.entries", kinds == want ? 1 : 0, 1);
        P.eq("turn.answer", lastText(s, K::assistant) == "Done: a level control, at 1.5." ? 1 : 0, 1);
        P.eq("turn.thinking_shown", lastText(s, K::thinking) == "A level control: one dial." ? 1 : 0, 1);
        P.eq("turn.dial_note", has(lastText(s, K::tool), "level") ? 1 : 0, 1);
        P.eq("turn.models_adaptive", static_cast<int64_t>(s.models.size()), 3);
        bool sonnetLevels = false;
        for (const pg::ChatModel& m : s.models)
            if (m.id == "claude-sonnet-5-5")
                sonnetLevels = m.efforts == std::vector<std::string>{ "low", "medium", "high", "xhigh" };
        P.eq("turn.model_levels", sonnetLevels ? 1 : 0, 1);
        P.eq("turn.usage", has(s.usage, "cached") ? 1 : 0, 1);
        P.eq("turn.idle", s.busy ? 1 : 0, 0);
    }

    // ---- REQUEST -------------------------------------------------------------------------------------------------------
    {
        const juce::var b0 = claude::parseJson(script->body(0));
        P.eq("request.model", str(b0, "model") == "claude-opus-5-5" ? 1 : 0, 1);
        P.eq("request.max_tokens", static_cast<int64_t>(static_cast<int>(b0.getProperty("max_tokens", 0))), 128000);
        const juce::var edits = b0.getProperty("context_management", {}).getProperty("edits", {});
        const juce::Array<juce::var> editList = arr(edits);
        P.eq("request.compaction_edit",
             editList.size() == 1 && str(editList[0], "type") == "compact_20260112"
                     && static_cast<int>(editList[0].getProperty("trigger", {}).getProperty("value", 0)) == 500000
                     && static_cast<bool>(editList[0].getProperty("pause_after_compaction", false))
                     && has(str(editList[0], "instructions"), "Do not call any tools while writing this summary; respond "
                                                              "with text only.") ? 1 : 0, 1);
        P.eq("request.stream", static_cast<bool>(b0.getProperty("stream", false)) ? 1 : 0, 1);
        const juce::var thinking = b0.getProperty("thinking", {});
        P.eq("request.thinking_adaptive", str(thinking, "type") == "adaptive" && str(thinking, "display") == "summarized" ? 1 : 0, 1);
        P.eq("request.effort", str(b0.getProperty("output_config", {}), "effort") == "medium" ? 1 : 0, 1);
        const juce::Array<juce::var> system = arr(b0.getProperty("system", {}));
        P.eq("request.system_cached_1h",
             system.size() == 1 && str(system[0].getProperty("cache_control", {}), "ttl") == "1h"
                     && str(system[0], "text") == pg::ChatAgent::systemPrompt() ? 1 : 0, 1);
        P.eq("request.auto_cache", str(b0.getProperty("cache_control", {}), "type") == "ephemeral" ? 1 : 0, 1);
        const juce::Array<juce::var> tools = arr(b0.getProperty("tools", {}));
        int eager = 0;
        for (const auto& t : tools)
            eager += static_cast<bool>(t.getProperty("eager_input_streaming", false)) ? 1 : 0;
        P.eq("request.tools", tools.size(), 23);               // 17, and listen, compare, trace, capture, projects and run_function
        P.eq("request.tools_eager", eager, 23);
        bool libraryEnum = false;
        for (const auto& t : tools)
            if (str(t, "name") == "add_library_file")
            {
                const juce::var name = t.getProperty("input_schema", {}).getProperty("properties", {}).getProperty("name", {});
                libraryEnum = arr(name.getProperty("enum", {})).size() == static_cast<int>(std::size(pg::kLibrary));
            }
        P.eq("request.library_enum", libraryEnum ? 1 : 0, 1);
        P.eq("request.fallbacks", str(b0, "fallbacks") == "default" ? 1 : 0, 1);
        P.eq("request.beta_header",
             script->header(1, "anthropic-beta") == "server-side-fallback-2026-07-01,compact-2026-01-12" ? 1 : 0, 1);
        P.eq("request.version", script->header(1, "anthropic-version") == claude::kApiVersion ? 1 : 0, 1);
        P.eq("request.key", script->header(1, "x-api-key") == fake::fakeKey() ? 1 : 0, 1);
        P.eq("request.host", script->hosts.size() > 1 && script->hosts[1] == claude::kHost
                                 && script->header(1, "authorization").empty() ? 1 : 0, 1);
        P.eq("request.no_sampling", b0.hasProperty("temperature") || b0.hasProperty("top_p") || b0.hasProperty("top_k") ? 1 : 0, 0);
        const juce::Array<juce::var> m0 = messagesOf(script->body(0));
        const juce::Array<juce::var> first = arr(m0.isEmpty() ? juce::var() : m0[0].getProperty("content", {}));
        P.eq("request.user_text", first.size() == 2 && str(first[0], "text") == "make a level control" ? 1 : 0, 1);
        P.eq("request.plugin_state", first.size() == 2 && str(first[1], "text").rfind("<plugin_state>", 0) == 0 ? 1 : 0, 1);
        const juce::Array<juce::var> m1 = messagesOf(script->body(1)), m2 = messagesOf(script->body(2));
        P.eq("request.append_only", extends(m1, m0) && extends(m2, m1) ? 1 : 0, 1);
        P.eq("request.alternates", alternates(m2) ? 1 : 0, 1);
        const juce::Array<juce::var> answer = arr(m1.size() > 1 ? m1[1].getProperty("content", {}) : juce::var());
        P.eq("request.signature_kept",
             answer.size() == 4 && str(answer[0], "signature") == "sig-1" && str(answer[0], "thinking") == "A level control: one dial."
                 ? 1 : 0, 1);
        const juce::Array<juce::var> results = arr(m1.size() > 2 ? m1[2].getProperty("content", {}) : juce::var());
        P.eq("request.results_by_id",
             results.size() == 2 && str(results[0], "tool_use_id") == "toolu_1" && str(results[1], "tool_use_id") == "toolu_2"
                     && !results[0].hasProperty("is_error") && !results[1].hasProperty("is_error") ? 1 : 0, 1);
    }

    // ---- CHOICE --------------------------------------------------------------------------------------------------------
    {
        agent.setModel("claude-sonnet-5-5");
        agent.setEffort("high");
        script->add(fake::Response::ok(fake::Sse().start("claude-sonnet-5-5").text("Sure.").end()));
        agent.send("thanks");
        agent.waitIdle();
        const int n = script->postCount();
        const juce::var b = claude::parseJson(script->body(n - 1));
        P.eq("choice.model", str(b, "model") == "claude-sonnet-5-5" ? 1 : 0, 1);
        P.eq("choice.effort", str(b.getProperty("output_config", {}), "effort") == "high" ? 1 : 0, 1);
        agent.setModel("claude-haiku-5-5");
        agent.setEffort("max");                         // haiku takes no max
        P.eq("choice.level_refused", agent.chatState().effort == "high" ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start("claude-haiku-5-5").text("Hi.").end()));
        agent.send("and again");
        agent.waitIdle();
        const juce::var h = claude::parseJson(script->body(script->postCount() - 1));
        P.eq("choice.haiku", str(h, "model") == "claude-haiku-5-5" ? 1 : 0, 1);
        P.eq("choice.no_fallbacks", h.hasProperty("fallbacks") ? 1 : 0, 0);
        P.eq("choice.no_compaction", h.hasProperty("context_management") ? 1 : 0, 0);
        P.eq("choice.own_max_tokens", static_cast<int64_t>(static_cast<int>(h.getProperty("max_tokens", 0))), 64000);
        P.eq("choice.no_beta", script->header(static_cast<int>(script->headers.size()) - 1, "anthropic-beta").empty() ? 1 : 0, 1);
        P.eq("choice.stored", pg::chatstore::loadChoice().model == "claude-haiku-5-5" ? 1 : 0, 1);

        // A change during a turn waits for the next: the turn's second request keeps the first's model.
        fake::Response slow = fake::Response::ok(fake::Sse().start().tool("toolu_s", "get_status", input({})).end("tool_use"));
        script->add(slow);
        script->add(fake::Response::ok(fake::Sse().start().text("Status read.").end()));
        agent.setModel("claude-opus-5-5");
        const int before = script->postCount();
        agent.send("status?");
        agent.setModel("claude-sonnet-5-5");            // while the turn runs (or before its first request: either way
        agent.waitIdle();                               // both of its requests have the same model)
        const std::string m1 = str(claude::parseJson(script->body(before)), "model");
        const std::string m2 = str(claude::parseJson(script->body(before + 1)), "model");
        P.eq("choice.fixed_for_turn", m1 == m2 ? 1 : 0, 1);
        agent.setModel("claude-opus-5-5");
        agent.setEffort("medium");
    }

    // ---- FAST ----------------------------------------------------------------------------------------------------------
    {
        const auto lastBody = [&] { return claude::parseJson(script->body(script->postCount() - 1)); };
        const auto lastBeta = [&] { return script->header(static_cast<int>(script->headers.size()) - 1, "anthropic-beta"); };
        P.eq("fast.off_at_first", agent.chatState().fast ? 1 : 0, 0);
        bool opusFast = false, sonnetFast = true;
        for (const pg::ChatModel& m : agent.chatState().models)
        {
            if (m.id == "claude-opus-5-5")
                opusFast = m.fast;
            if (m.id == "claude-sonnet-5-5")
                sonnetFast = m.fast;
        }
        P.eq("fast.models", opusFast && !sonnetFast ? 1 : 0, 1);

        script->add(fake::Response::ok(fake::Sse().start().text("Standard.").end()));
        agent.send("a standard answer");
        agent.waitIdle();
        const juce::var plain = lastBody();
        P.eq("fast.standard_no_speed", !plain.hasProperty("speed") && plain.hasProperty("fallbacks") ? 1 : 0, 1);

        agent.setFast(true);
        P.eq("fast.chosen", agent.chatState().fast && pg::chatstore::loadChoice().fast ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Quick.").end("end_turn", 321, "fast")));
        agent.send("a fast answer");
        agent.waitIdle();
        const juce::var quick = lastBody();
        P.eq("fast.speed_asked", str(quick, "speed") == "fast" ? 1 : 0, 1);
        P.eq("fast.no_fallbacks", quick.hasProperty("fallbacks") ? 1 : 0, 0);
        const std::string beta = lastBeta();
        P.eq("fast.betas", has(beta, "compact-2026-01-12") && !has(beta, "server-side-fallback")
                               && !has(beta, "fast-mode") ? 1 : 0, 1);
        P.eq("fast.footer_says_fast", has(agent.chatState().usage, ", fast") ? 1 : 0, 1);

        // Busy: a 429 (its retry-after waited once), then another: the turn goes on at standard speed.
        script->add(fake::Response::failure(429, "rate_limit_error", "Fast mode rate limit exceeded", 1));
        script->add(fake::Response::failure(429, "rate_limit_error", "Fast mode rate limit exceeded", 1));
        script->add(fake::Response::ok(fake::Sse().start().text("At standard speed.").end()));
        int before = script->postCount();
        agent.send("busy now");
        agent.waitIdle();
        P.eq("fast.busy_requests", script->postCount() - before, 3);
        const juce::var third = lastBody();
        P.eq("fast.busy_standard", !third.hasProperty("speed") && third.hasProperty("fallbacks")
                                       && str(claude::parseJson(script->body(before)), "speed") == "fast" ? 1 : 0, 1);
        P.eq("fast.busy_note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "Fast mode is busy") ? 1 : 0, 1);
        P.eq("fast.busy_answered", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "At standard speed." ? 1 : 0, 1);
        P.eq("fast.busy_still_chosen", agent.chatState().fast ? 1 : 0, 1);

        // Refused: a 400 about the speed. The turn goes on at standard speed, and fast mode is off.
        script->add(fake::Response::failure(400, "invalid_request_error", "speed 'fast' is not available for this organization"));
        script->add(fake::Response::ok(fake::Sse().start().text("Fine.").end()));
        before = script->postCount();
        agent.send("refused now");
        agent.waitIdle();
        P.eq("fast.refused_requests", script->postCount() - before, 2);
        P.eq("fast.refused_standard", !lastBody().hasProperty("speed") ? 1 : 0, 1);
        P.eq("fast.refused_off", !agent.chatState().fast && !pg::chatstore::loadChoice().fast ? 1 : 0, 1);
        P.eq("fast.refused_note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "not open") ? 1 : 0, 1);

        // A model that takes no fast mode asks for no speed, chosen or not.
        agent.setFast(true);
        agent.setModel("claude-sonnet-5-5");
        script->add(fake::Response::ok(fake::Sse().start("claude-sonnet-5-5").text("Sonnet.").end()));
        agent.send("on sonnet");
        agent.waitIdle();
        P.eq("fast.not_on_sonnet", !lastBody().hasProperty("speed") ? 1 : 0, 1);

        // Claude Opus 5 takes fast mode in preview: its fast requests send fast mode's beta. Claude Opus 4.8's ended on
        // 2026-11-30: listed without it, no speed asked, and fast mode stays chosen for the models that take it.
        script->models = fake::modelsBody({ { "claude-opus-5-5", "Claude Opus 5.5", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-sonnet-5-5", "Claude Sonnet 5.5", true, { "low", "medium", "high", "xhigh" } },
                                            { "claude-haiku-5-5", "Claude Haiku 5.5", true, { "low", "medium", "high" }, 64000, false },
                                            { "claude-opus-5", "Claude Opus 5", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-opus-4-8", "Claude Opus 4.8", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-old-4", "Claude Old 4", false, {} } });
        agent.setTransport(std::make_unique<fake::Transport>(script));   // the models are asked for again
        script->add(fake::Response::ok(fake::Sse().start("claude-sonnet-5-5").text("Listed.").end()));
        agent.send("list them");
        agent.waitIdle();
        agent.setModel("claude-opus-4-8");
        script->add(fake::Response::ok(fake::Sse().start("claude-opus-4-8").text("Standard.").end()));
        agent.send("on opus 4.8");
        agent.waitIdle();
        bool opus48 = false, opus48Fast = false;
        for (const pg::ChatModel& m : agent.chatState().models)
            if (m.id == "claude-opus-4-8")
            {
                opus48 = true;
                opus48Fast = m.fast;
            }
        P.eq("fast.ended_on_opus_4_8", opus48 && !opus48Fast && !lastBody().hasProperty("speed") && !has(lastBeta(), "fast-mode")
                                           && agent.chatState().fast ? 1 : 0, 1);
        agent.setModel("claude-opus-5");
        script->add(fake::Response::ok(fake::Sse().start("claude-opus-5").text("Preview.").end("end_turn", 321, "fast")));
        agent.send("on opus 5");
        agent.waitIdle();
        P.eq("fast.preview_speed", str(lastBody(), "speed") == "fast" ? 1 : 0, 1);
        P.eq("fast.preview_beta", has(lastBeta(), "fast-mode-2026-02-01") && !has(lastBeta(), "server-side-fallback") ? 1 : 0, 1);

        // Claude Fable 5.2, listed: fast mode without a beta, and "fallbacks" at standard speed.
        script->models = fake::modelsBody({ { "claude-opus-5-5", "Claude Opus 5.5", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-sonnet-5-5", "Claude Sonnet 5.5", true, { "low", "medium", "high", "xhigh" } },
                                            { "claude-haiku-5-5", "Claude Haiku 5.5", true, { "low", "medium", "high" }, 64000, false },
                                            { "claude-opus-4-8", "Claude Opus 4.8", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-fable-5-2", "Claude Fable 5.2", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-opus-5-6", "Claude Opus 5.6", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-sonnet-5-6", "Claude Sonnet 5.6", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-old-4", "Claude Old 4", false, {} } });
        agent.setModel("claude-opus-5-5");
        agent.setTransport(std::make_unique<fake::Transport>(script));
        script->add(fake::Response::ok(fake::Sse().start().text("Listed.").end("end_turn", 321, "fast")));
        agent.send("list them again");
        agent.waitIdle();
        bool fableFast = false;
        for (const pg::ChatModel& m : agent.chatState().models)
            fableFast = fableFast || (m.id == "claude-fable-5-2" && m.fast);
        P.eq("fast.fable_listed", fableFast ? 1 : 0, 1);
        agent.setModel("claude-fable-5-2");
        script->add(fake::Response::ok(fake::Sse().start("claude-fable-5-2").text("Fast.").end("end_turn", 321, "fast")));
        agent.send("on fable, fast");
        agent.waitIdle();
        P.eq("fast.fable_no_beta", str(lastBody(), "speed") == "fast" && !has(lastBeta(), "fast-mode-2026-02-01")
                                       && !lastBody().hasProperty("fallbacks") ? 1 : 0, 1);
        // The 5.6 models: no fast mode, and "fallbacks" as on 5.5.
        int with = 0;
        for (const char* id : { "claude-opus-5-6", "claude-sonnet-5-6" })
        {
            agent.setModel(id);
            script->add(fake::Response::ok(fake::Sse().start(id).text("Standard.").end()));
            agent.send("on 5.6");
            agent.waitIdle();
            with += str(lastBody(), "model") == id && !lastBody().hasProperty("speed") && str(lastBody(), "fallbacks") == "default"
                            && has(lastBeta(), "server-side-fallback-2026-07-01") ? 1 : 0;
        }
        P.eq("fast.fallbacks_on_5_6", with, 2);
        agent.setModel("claude-fable-5-2");
        agent.setFast(false);
        script->add(fake::Response::ok(fake::Sse().start("claude-fable-5-2").text("Standard.").end()));
        agent.send("on fable, standard");
        agent.waitIdle();
        P.eq("fast.fable_fallbacks", str(lastBody(), "fallbacks") == "default" && has(lastBeta(), "server-side-fallback-2026-07-01")
                                         ? 1 : 0, 1);

        agent.setFast(false);
        agent.setModel("claude-opus-5-5");
    }

    // ---- TRIGGER: the summaries' trigger follows the model's window ----------------------------------------------------
    {
        // What every request carries before any conversation, at about four bytes a token.
        const std::size_t promptBytes = pg::ChatAgent::systemPrompt().size();
        const std::size_t toolBytes = claude::toJson(pg::ChatAgent::toolDefinitions()).size();
        std::printf("every request: the system prompt %zu bytes (about %zu tokens), the tools %zu bytes (about %zu tokens), "
                    "%zu bytes in all (about %zu tokens)\n",
                    promptBytes, promptBytes / 4, toolBytes, toolBytes / 4, promptBytes + toolBytes, (promptBytes + toolBytes) / 4);
        const auto lastBody = [&] { return claude::parseJson(script->body(script->postCount() - 1)); };
        const auto triggerOf = [&](const juce::var& body) {
            const juce::Array<juce::var> edits = arr(body.getProperty("context_management", {}).getProperty("edits", {}));
            return edits.size() == 1 ? static_cast<int>(edits[0].getProperty("trigger", {}).getProperty("value", 0)) : 0;
        };
        const std::string listed = script->models;
        script->models = fake::modelsBody({ { "claude-opus-5-5", "Claude Opus 5.5", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-sonnet-5-5", "Claude Sonnet 5.5", true, { "low", "medium", "high", "xhigh" }, 128000, true, 200000 },
                                            { "claude-fable-5-2", "Claude Fable 5.2", true, { "low", "medium", "high", "xhigh", "max" }, 128000, true, 0 } });
        agent.setTransport(std::make_unique<fake::Transport>(script));   // the models are asked for again
        int windowOpus = 0, windowFable = -1;
        const auto send = [&](const std::string& model, const std::string& words) {
            agent.setModel(model);
            script->add(fake::Response::ok(fake::Sse().start(model).text("Fine.").end()));
            agent.send(words);
            agent.waitIdle();
            return triggerOf(lastBody());
        };
        P.eq("trigger.million", static_cast<int64_t>(send("claude-opus-5-5", "on a million")), 500000);
        for (const pg::ChatModel& m : agent.chatState().models)
        {
            windowOpus = m.id == "claude-opus-5-5" ? m.window : windowOpus;
            windowFable = m.id == "claude-fable-5-2" ? m.window : windowFable;
        }
        P.eq("trigger.window_read", static_cast<int64_t>(windowOpus), 1000000);
        P.eq("trigger.window_unsaid", static_cast<int64_t>(windowFable), 0);
        P.eq("trigger.two_hundred", static_cast<int64_t>(send("claude-sonnet-5-5", "on two hundred")), 150000);
        P.eq("trigger.unsaid", static_cast<int64_t>(send("claude-fable-5-2", "on one unsaid")), 150000);
        // Before the models list answers (here it cannot be read): the built-in list, whose models read a million.
        {
            pg::Processor fresh;
            auto unlisted = std::make_shared<fake::Script>();
            unlisted->modelsStatus = 529;
            fresh.chatAgent().setTransport(std::make_unique<fake::Transport>(unlisted));
            unlisted->add(fake::Response::ok(fake::Sse().start().text("Built in.").end()));
            fresh.chatAgent().send("before the list");
            fresh.chatAgent().waitIdle();
            const juce::Array<juce::var> edits =
                arr(claude::parseJson(unlisted->body(0)).getProperty("context_management", {}).getProperty("edits", {}));
            P.eq("trigger.built_in", static_cast<int64_t>(edits.size() == 1 ? static_cast<int>(edits[0].getProperty("trigger", {}).getProperty("value", 0)) : 0),
                 500000);
        }
        script->models = listed;
        agent.setTransport(std::make_unique<fake::Transport>(script));
        agent.setModel("claude-opus-5-5");
        script->add(fake::Response::ok(fake::Sse().start().text("Listed.").end()));
        agent.send("back to the list");
        agent.waitIdle();
    }

    // ---- INVALID -------------------------------------------------------------------------------------------------------
    {
        script->add(fake::Response::ok(fake::Sse().start().toolUse("toolu_9", "write_file", "{\"name\": \"x.fm\", \"content\": ")
                                           .end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Sorry, again.").end()));
        agent.send("write x.fm");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> results = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
        P.eq("invalid.error_result",
             results.size() == 1 && static_cast<bool>(results[0].getProperty("is_error", false))
                     && has(str(results[0], "content"), "INVALID_JSON") ? 1 : 0, 1);
        bool wrote = false;
        for (const pg::SourceFile& f : processor.editorPort().draft().files)
            wrote = wrote || f.name == "x.fm";
        P.eq("invalid.ran_nothing", wrote ? 1 : 0, 0);
        P.eq("invalid.turn_went_on", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Sorry, again." ? 1 : 0, 1);
        // An input whose text is not one JSON object, though a lenient parser reads one from it: nothing runs.
        script->add(fake::Response::ok(fake::Sse().start()
                                           .toolUse("toolu_9a", "write_file", "{\"name\": \"x.fm\", \"content\": \"// x\\n\"} and more")
                                           .toolUse("toolu_9b", "write_file", "{\"name\": \"x.fm\", \"content\": \"// a\\.b\\n\"}").end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Once more, then.").end()));
        agent.send("write x.fm again");
        agent.waitIdle();
        const juce::Array<juce::var> lm = messagesOf(script->body(script->postCount() - 1));
        int invalid = 0;
        for (const auto& b : arr(lm.isEmpty() ? juce::var() : lm[lm.size() - 1].getProperty("content", {})))
            invalid += static_cast<bool>(b.getProperty("is_error", false)) && has(str(b, "content"), "INVALID_JSON") ? 1 : 0;
        const pg::Draft after = processor.editorPort().draft();
        P.eq("invalid.lenient_refused", invalid == 2 && pg::findFile(after.files, "x.fm") == nullptr ? 1 : 0, 1);
    }

    // ---- THROWN: an exception inside the plugin (fminus/Failure.h's seam) ---------------------------------------------
    {
        const std::string tail = "; this is not a fault in your program";
        // A tool that throws: its error result in words, and the turn goes on.
        script->add(fake::Response::ok(fake::Sse().start().toolUse("toolu_t1", "get_status", "{}").end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Carried on.").end()));
        pg::failure::plant("tool", pg::failure::Kind::runtime);
        agent.send("what plays?");
        agent.waitIdle();
        pg::failure::unplant();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> results = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
        std::printf("THROWN tool: %s\n", results.isEmpty() ? "-" : str(results[0], "content").c_str());
        P.eq("thrown.tool_error_result",
             results.size() == 1 && static_cast<bool>(results[0].getProperty("is_error", false))
                     && has(str(results[0], "content"), "the plugin itself failed while running get_status: a planted failure" + tail
                                                            + ". What it had done before it failed stands.") ? 1 : 0, 1);
        P.eq("thrown.tool_turn_went_on", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Carried on." ? 1 : 0, 1);

        // A turn that throws: it ends in words, the chat free; the next message is taken.
        const int posts = script->postCount();
        pg::failure::plant("turn", pg::failure::Kind::badAlloc);
        agent.send("hello?");
        agent.waitIdle();
        pg::failure::unplant();
        const pg::ChatState after = agent.chatState();
        std::printf("THROWN turn: %s\n", lastText(after, pg::ChatEntry::Kind::error).c_str());
        P.eq("thrown.turn_in_words", !after.busy && script->postCount() == posts
                                         && lastText(after, pg::ChatEntry::Kind::error)
                                                == "The turn stopped: the plugin itself failed while answering: out of memory" + tail + "."
                                         ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Back again.").end()));
        agent.send("and now?");
        agent.waitIdle();
        P.eq("thrown.turn_next", !agent.chatState().busy && lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Back again."
                                     ? 1 : 0, 1);

        // An MCP call that throws answers its caller in words; the chat is free, and the next call is answered.
        const auto mcpText = [](const pg::ChatAgent::McpResult& r) {
            std::string all;
            for (const auto& b : arr(r.content))
                all += str(b, "text") + "\n";
            return all;
        };
        pg::failure::plant("mcp", pg::failure::Kind::other);
        const pg::ChatAgent::McpResult bad = agent.mcpCall("measure_output", input({}));
        pg::failure::unplant();
        const pg::ChatAgent::McpResult good = agent.mcpCall("get_status", input({}));
        P.eq("thrown.mcp_answers", bad.isError && has(mcpText(bad), "the plugin itself failed while running measure_output: an "
                                                                       "unknown error" + tail) ? 1 : 0, 1);
        P.eq("thrown.mcp_next", !good.isError && !agent.chatState().busy && !mcpText(good).empty() ? 1 : 0, 1);
    }

    // ---- LIMIT ---------------------------------------------------------------------------------------------------------
    {
        const auto lastMessages = [&] { return messagesOf(script->body(script->postCount() - 1)); };
        // Cut off once: the turn goes on.
        script->add(fake::Response::ok(fake::Sse().start().thinking("Designing every part", "sig-l1").end("max_tokens", 128000)));
        script->add(fake::Response::ok(fake::Sse().start().text("Writing it now.").end()));
        int before = script->postCount();
        agent.send("a big synth");
        agent.waitIdle();
        P.eq("limit.carried_on", script->postCount() - before, 2);
        const juce::Array<juce::var> m = lastMessages();
        P.eq("limit.told", !m.isEmpty() && says(m[m.size() - 1], "was cut off") && alternates(m) ? 1 : 0, 1);
        bool signedThinking = false;
        for (const auto& b : arr(m.size() >= 2 ? m[m.size() - 2].getProperty("content", {}) : juce::var()))
            signedThinking = signedThinking || (str(b, "type") == "thinking" && str(b, "signature") == "sig-l1");
        P.eq("limit.reply_kept", signedThinking ? 1 : 0, 1);
        P.eq("limit.note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "goes on from where it stopped") ? 1 : 0, 1);
        P.eq("limit.answered", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Writing it now." ? 1 : 0, 1);
        P.eq("limit.no_note_at_medium", m.size() >= 3 && says(m[m.size() - 3], "a big synth")
                                            && !says(m[m.size() - 3], "counts toward one limit") ? 1 : 0, 1);

        // Cut off twice in a row: the turn ends, and the next message goes.
        script->add(fake::Response::ok(fake::Sse().start().thinking("Still designing", "sig-l2").end("max_tokens", 128000)));
        script->add(fake::Response::ok(fake::Sse().start().thinking("And more", "sig-l3").end("max_tokens", 128000)));
        before = script->postCount();
        agent.send("and the filter");
        agent.waitIdle();
        P.eq("limit.twice_requests", script->postCount() - before, 2);
        P.eq("limit.twice_note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "twice in a row") ? 1 : 0, 1);
        const juce::Array<juce::var> saved = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        P.eq("limit.twice_valid", !saved.isEmpty() && str(saved[saved.size() - 1], "role") == "assistant" && alternates(saved) ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Going on.").end()));
        agent.send("continue");
        agent.waitIdle();
        const juce::Array<juce::var> next = lastMessages();
        P.eq("limit.continue", alternates(next) && says(next[next.size() - 1], "continue")
                                   && lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Going on." ? 1 : 0, 1);

        // A tool call cut off twice: error results, and the turn ends with them.
        script->add(fake::Response::ok(fake::Sse().start().toolUse("toolu_c1", "write_file", "{\"name\": \"big.fm\", \"content\": \"// half")
                                           .end("max_tokens", 128000)));
        script->add(fake::Response::ok(fake::Sse().start().toolUse("toolu_c2", "write_file", "{\"name\": \"big.fm\", \"content\": \"// less")
                                           .end("max_tokens", 128000)));
        before = script->postCount();
        agent.send("write big.fm");
        agent.waitIdle();
        P.eq("limit.tool_requests", script->postCount() - before, 2);
        const juce::Array<juce::var> h = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        const juce::Array<juce::var> r = arr(h.isEmpty() ? juce::var() : h[h.size() - 1].getProperty("content", {}));
        P.eq("limit.tool_results", r.size() == 1 && str(r[0], "tool_use_id") == "toolu_c2"
                                       && static_cast<bool>(r[0].getProperty("is_error", false))
                                       && has(str(r[0], "content"), "cut off") && alternates(h) ? 1 : 0, 1);
        bool wrote = false;
        for (const pg::SourceFile& f : processor.editorPort().draft().files)
            wrote = wrote || f.name == "big.fm";
        P.eq("limit.tool_ran_nothing", wrote ? 1 : 0, 0);

        // At max effort the user's message says what a reply holds.
        agent.setEffort("max");
        script->add(fake::Response::ok(fake::Sse().start().text("Noted.").end()));
        agent.send("think hard");
        agent.waitIdle();
        const juce::Array<juce::var> hard = lastMessages();
        P.eq("limit.note_at_max", !hard.isEmpty() && says(hard[hard.size() - 1], "counts toward one limit of about 128K tokens")
                                      && alternates(hard) ? 1 : 0, 1);
        agent.setEffort("medium");
    }

    // ---- RETRY ---------------------------------------------------------------------------------------------------------
    {
        script->add(fake::Response::failure(529, "overloaded_error", "Overloaded", 1));
        script->add(fake::Response::ok(fake::Sse().start().text("Back.").end()));
        const int before = script->postCount();
        agent.send("are you there?");
        agent.waitIdle();
        P.eq("retry.asked_twice", script->postCount() - before, 2);
        P.eq("retry.answered", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Back." ? 1 : 0, 1);
        P.eq("retry.same_request", script->body(before) == script->body(before + 1) ? 1 : 0, 1);
    }

    // ---- ERROR ---------------------------------------------------------------------------------------------------------
    {
        script->add(fake::Response::failure(401, "authentication_error", "invalid x-api-key"));
        const int before = script->postCount();
        agent.send("one");
        agent.waitIdle();
        P.eq("error.not_retried", script->postCount() - before, 1);
        P.eq("error.says_why", has(lastText(agent.chatState(), pg::ChatEntry::Kind::error), "invalid x-api-key") ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Answer.").end()));
        agent.send("two");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> last = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
        bool one = false, two = false;
        for (const auto& b : last)
        {
            one = one || str(b, "text") == "one";
            two = two || str(b, "text") == "two";
        }
        P.eq("error.next_joins", one && two ? 1 : 0, 1);
        P.eq("error.alternates", alternates(m) ? 1 : 0, 1);

        // A page of a proxy's in Windows-1252, and one in UTF-8 with a stray byte.
        const auto page = [&](const std::string& body) {
            script->add(fake::Response{ 403, {}, body, -1, false, 11, {} });
            agent.send("three");
            agent.waitIdle();
            return lastText(agent.chatState(), pg::ChatEntry::Kind::error);
        };
        const std::string latin = page("<title>Acc\xE8s refus\xE9</title> Votre demande \xE0 l\x92" "API a \xE9t\xE9 bloqu\xE9" "e " + std::string(400, '.'));
        std::printf("INFO     error: %s\n", latin.c_str());
        P.eq("error.page_1252", has(latin, "Acc\xC3\xA8s refus\xC3\xA9</title> Votre demande \xC3\xA0 l\xE2\x80\x99" "API a \xC3\xA9t\xC3\xA9 bloqu\xC3\xA9" "e") ? 1 : 0, 1);
        P.eq("error.page_utf8", has(page("Acc\xC3\xA8s refus\xC3\xA9 \xE2\x82\xAC \xE9 fin"), "Acc\xC3\xA8s refus\xC3\xA9 \xE2\x82\xAC \xC3\xA9 fin") ? 1 : 0, 1);
        P.eq("error.page_json", has(page("{\"error\":{\"message\":\"refus\xE9\"}}"), "(refus\xC3\xA9)") ? 1 : 0, 1);
        P.eq("error.page_kept", has(agent.saveState(true), "refus") && pg::ChatAgent::adoptable(agent.saveState(true)) ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Through again.").end()));
        agent.send("four");
        agent.waitIdle();
    }

    // ---- REFUSAL -------------------------------------------------------------------------------------------------------
    {
        script->add(fake::Response::ok(fake::Sse().start().thinking("hm", "sig-r").text("I can't help with").end("refusal")));
        agent.send("something it declines");
        agent.waitIdle();
        P.eq("refusal.error_entry", has(lastText(agent.chatState(), pg::ChatEntry::Kind::error), "declined") ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("OK.").end()));
        agent.send("something else");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> refused = arr(m.size() >= 2 ? m[m.size() - 2].getProperty("content", {}) : juce::var());
        P.eq("refusal.text_only", refused.size() == 1 && str(refused[0], "type") == "text"
                                          && str(refused[0], "text") == "I can't help with" ? 1 : 0, 1);
        P.eq("refusal.alternates", alternates(m) ? 1 : 0, 1);
    }

    // ---- FALLBACK ------------------------------------------------------------------------------------------------------
    {
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .thinking("t", "sig-f")
                                           .text("Part one. ")
                                           .fallback("claude-opus-5-5", "claude-sonnet-5-5")
                                           .thinking("u", "sig-g")
                                           .text("Part two.")
                                           .end()));
        agent.send("a long one");
        agent.waitIdle();
        P.eq("fallback.note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "declined this request") ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("OK.").end()));
        agent.send("go on");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> c = arr(m.size() >= 2 ? m[m.size() - 2].getProperty("content", {}) : juce::var());
        P.eq("fallback.history",
             c.size() == 4 && str(c[0], "text") == "Part one. " && str(c[1], "type") == "fallback"
                     && str(c[1].getProperty("to", {}), "model") == "claude-sonnet-5-5" && str(c[2], "type") == "thinking"
                     && str(c[2], "signature") == "sig-g" && str(c[3], "text") == "Part two." ? 1 : 0, 1);
        // Before the block a search with its result stays; one without, a tool call and the thinking go.
        const juce::var found = input({ { "type", "web_search_tool_result" }, { "tool_use_id", "srvtoolu_f1" },
                                        { "content", juce::Array<juce::var>() } });
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .thinking("t", "sig-h")
                                           .serverTool("srvtoolu_f1", "web_search", input({ { "query", "gain" } }))
                                           .whole(found)
                                           .tool("toolu_f", "get_status", input({}))
                                           .serverTool("srvtoolu_f2", "web_search", input({ { "query", "more" } }))
                                           .fallback("claude-opus-5-5", "claude-sonnet-5-5")
                                           .text("Carried on.")
                                           .end()));
        agent.send("another long one");
        agent.waitIdle();
        // On a fast request, which asks for no fallbacks, the block's beta still goes.
        agent.setFast(true);
        script->add(fake::Response::ok(fake::Sse().start().text("OK.").end("end_turn", 321, "fast")));
        agent.send("go on, fast");
        agent.waitIdle();
        agent.setFast(false);
        const juce::var fastBody = claude::parseJson(script->body(script->postCount() - 1));
        const juce::Array<juce::var> fm = arr(fastBody.getProperty("messages", {}));
        std::string types;
        for (const auto& b : arr(fm.size() >= 2 ? fm[fm.size() - 2].getProperty("content", {}) : juce::var()))
            types += str(b, "type") + " ";
        std::printf("a fallback after searches: %s\n", types.c_str());
        P.eq("fallback.pairs_kept", types == "server_tool_use web_search_tool_result fallback text " && !has(claude::toJson(fastBody), "srvtoolu_f2") ? 1 : 0, 1);
        P.eq("fallback.beta_with_block", str(fastBody, "speed") == "fast" && !fastBody.hasProperty("fallbacks")
                                             && has(script->header(static_cast<int>(script->headers.size()) - 1, "anthropic-beta"),
                                                    "server-side-fallback-2026-07-01") ? 1 : 0, 1);
    }

    // ---- CONTEXT -------------------------------------------------------------------------------------------------------
    {
        // The plugin's state in the last request's last user message ("" when it carries none).
        const auto lastState = [&] {
            const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
            if (m.isEmpty())
                return std::string();
            for (const auto& b : arr(m[m.size() - 1].getProperty("content", {})))
                if (str(b, "text").rfind("<plugin_state>", 0) == 0)
                    return str(b, "text");
            return std::string();
        };
        processor.getParameters()[0]->setValueNotifyingHost(0.3f);     // the dials changed: a state goes
        script->add(fake::Response::ok(fake::Sse().start().text("Noted.").end()));
        agent.send("what do you see?");
        agent.waitIdle();
        const std::string seen = lastState();
        P.eq("context.seen_file_named", has(seen, "<file name=\"program.fm\" lines=") && has(seen, "unchanged=\"true\"") ? 1 : 0, 1);
        P.eq("context.seen_file_no_text", has(seen, "left[i] *= level[i]") || has(seen, "return false;") ? 0 : 1, 1);
        pg::Draft d = processor.editorPort().draft();
        d.files[0].text += "// a comment of the user's\n";
        processor.editorPort().setDraft(d);
        script->add(fake::Response::ok(fake::Sse().start().text("Seen.").end()));
        agent.send("and now?");
        agent.waitIdle();
        P.eq("context.edited_file_sent", has(lastState(), "// a comment of the user's") ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Same.").end()));
        agent.send("again?");
        agent.waitIdle();
        P.eq("context.nothing_changed_nothing_sent", lastState().empty() ? 1 : 0, 1);

        // ---- SEEN ----------------------------------------------------------------------------------------------------
        const auto firstText = [](const pg::ChatAgent::McpResult& r) {
            const juce::Array<juce::var> c = arr(r.content);
            std::string all;
            for (const auto& b : c)
                all += str(b, "text") + "\n";
            return all;
        };
        const auto tokenOf = [](const std::string& status) {
            const std::size_t at = status.rfind("Token: ");
            return at == std::string::npos ? std::string() : status.substr(at + 7, status.find(' ', at + 7) - at - 7);
        };
        const std::string desktops = processor.editorPort().draft().files[0].text + "// Claude Desktop's\n";
        const pg::ChatAgent::McpResult wrote = agent.mcpCall("write_file", input({ { "name", "program.fm" }, { "content", juce::String(desktops) } }));
        script->add(fake::Response::ok(fake::Sse().start().text("Seen.").end()));
        agent.send("what changed?");
        agent.waitIdle();
        P.eq("seen.desktop_write_goes_to_the_chat", !wrote.isError && has(lastState(), "// Claude Desktop's") ? 1 : 0, 1);
        d = processor.editorPort().draft();
        d.files[0].text += "// the user's second\n";
        processor.editorPort().setDraft(d);
        const pg::ChatAgent::McpResult read = agent.mcpCall("read_file", input({ { "name", "program.fm" } }));
        script->add(fake::Response::ok(fake::Sse().start().text("Seen again.").end()));
        agent.send("and this?");
        agent.waitIdle();
        P.eq("seen.desktop_read_goes_to_the_chat", has(firstText(read), "// the user's second") && has(lastState(), "// the user's second") ? 1 : 0, 1);
        // Claude Desktop's own record: what it read is no change; the chat's write is.
        const std::string token = tokenOf(firstText(agent.mcpCall("get_status", input({}))));
        const std::string chats = d.files[0].text + "// the chat's own\n";
        script->add(fake::Response::ok(fake::Sse().start().tool("toolu_seen", "write_file", input({ { "name", "program.fm" }, { "content", juce::String(chats) } })).end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Added.").end()));
        agent.send("add a line");
        agent.waitIdle();
        const std::string since = firstText(agent.mcpCall("get_status", input({ { "since", juce::String(token) } })));
        std::printf("get_status since, after the chat's write:\n%s", since.c_str());
        P.eq("seen.chat_write_new_to_desktop", !token.empty() && has(since, "the plugin's own chat edited program.fm")
                                                   && has(since, "+// the chat's own") && !has(since, "+// the user's second") ? 1 : 0, 1);
        const std::string after = firstText(agent.mcpCall("get_status", input({ { "since", juce::String(tokenOf(since)) } })));
        P.eq("seen.then_as_desktop_saw_it", has(after, "Nothing changed since your last look") && has(after, "The files are as they were at that token") ? 1 : 0, 1);

        // ---- LAYOUT --------------------------------------------------------------------------------------------------
        // A netlist's drawing (its *@ lines, fminus/CirDoc.h) is no change to the program: a netlist goes without its
        // *@ lines, saying how many it left out; a change to them alone sends no state; with a dial moved too, the
        // state says these files play and sends no file again; get_status says these files.
        {
            const std::string drawn = cir::written(pg::findLibraryFile("diodetone.cir")->source);
            int layoutLines = 0;
            for (std::size_t at = 0; at < drawn.size();)
            {
                const std::size_t end = std::min(drawn.find('\n', at), drawn.size());
                layoutLines += cir::isLayoutLine(std::string_view(drawn).substr(at, end - at)) ? 1 : 0;
                at = end + 1;
            }
            pg::Draft dl = processor.editorPort().draft();
            dl.files.push_back({ "pedal.cir", drawn });
            processor.editorPort().setDraft(dl);
            processor.editorPort().run(dl.files);
            processor.settle();
            script->add(fake::Response::ok(fake::Sse().start().text("A circuit.").end()));
            agent.send("there is a circuit");
            agent.waitIdle();
            const std::string first = lastState();
            P.eq("layout.netlist_without_its_drawing", layoutLines > 10 && has(first, "<file name=\"pedal.cir\">") && has(first, "R1     in a  2.2k")
                                                           && !has(first, "*@ ") && has(first, "(" + std::to_string(layoutLines) + " layout lines left out: read_file shows them)") ? 1 : 0, 1);
            P.eq("layout.plays", has(first, "What plays: these files") ? 1 : 0, 1);
            const auto moved = [&](const std::string& from, const std::string& to) {
                pg::Draft d2 = processor.editorPort().draft();
                const std::size_t at = d2.files.back().text.find(from);
                if (at != std::string::npos)
                    d2.files.back().text.replace(at, from.size(), to);
                processor.editorPort().setDraft(d2);
                return at != std::string::npos;
            };
            const bool redrawn = moved("*@ part R1 6,0", "*@ part R1 6,-4");
            script->add(fake::Response::ok(fake::Sse().start().text("Same.").end()));
            agent.send("I moved a part");
            agent.waitIdle();
            P.eq("layout.redraw_sends_no_state", redrawn && lastState().empty() ? 1 : 0, 1);
            processor.getParameters()[0]->setValueNotifyingHost(0.6f);
            moved("*@ part R1 6,-4", "*@ part R1 6,-8");
            script->add(fake::Response::ok(fake::Sse().start().text("Noted.").end()));
            agent.send("and a dial");
            agent.waitIdle();
            const std::string second = lastState();
            std::printf("plugin_state after a redraw and a dial:\n%s\n", second.c_str());
            P.eq("layout.state_these_files", has(second, "What plays: these files") && has(second, "<file name=\"pedal.cir\" lines=")
                                                 && has(second, "unchanged=\"true\"") && !has(second, "R1     in a  2.2k") ? 1 : 0, 1);
            P.eq("layout.get_status_these_files", has(firstText(agent.mcpCall("get_status", input({}))), "What plays: these files") ? 1 : 0, 1);
            // compare: what plays and the editor's files are the same program (cir::sameProgram)
            const std::string compared = firstText(agent.mcpCall("compare", input({ { "a", "playing" }, { "b", "editor" } })));
            std::printf("compare after a redraw:\n%s\n", compared.c_str());
            P.eq("layout.compare_same_program", has(compared, "Source, B against A: the same program (only a netlist's drawing") ? 1 : 0, 1);
        }
    }

    // ---- MEASURE -------------------------------------------------------------------------------------------------------
    {
        juce::Array<juce::var> notes;
        notes.add(60);
        script->add(fake::Response::ok(fake::Sse().start().tool("toolu_m", "measure_output",
                                                                 input({ { "notes", juce::var(notes) },
                                                                         { "dials", input({ { "level", 0.5 } }) } }))
                                           .end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Measured.").end()));
        agent.send("how does it sound?");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> results = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
        const std::string report = results.isEmpty() ? std::string() : str(results[0], "content");
        std::printf("measure_output, through the agent:\n%s", report.c_str());
        P.eq("measure.report", has(report, "Rendered offline") && has(report, "level 0.5") ? 1 : 0, 1);
        P.eq("measure.kind", has(report, pg::product::kIsInstrument ? "Note 60" : "Sine 220 Hz") ? 1 : 0, 1);
        // The CPU line keeps its numbers; what they time is the guide's (the metrics' lines).
        P.eq("measure.cpu_numbers_only", has(report, "\nCPU: ") && has(report, "of one core") && !has(report, "wall clock")
                                             && !has(report, "held still") && !has(report, "frozen copy") ? 1 : 0, 1);
        P.eq("measure.entry", lastText(agent.chatState(), pg::ChatEntry::Kind::tool) == "measured the sound" ? 1 : 0, 1);
    }

    // ---- VIEW ----------------------------------------------------------------------------------------------------------
    {
        script->add(fake::Response::ok(fake::Sse().start().tool("toolu_v1", "view_panel", input({})).end("tool_use")));
        script->add(fake::Response::ok(
            fake::Sse().start().tool("toolu_v2", "view_panel", input({ { "view", "window" } })).end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("It looks tidy.").end()));
        const bool viewBefore = processor.editorPort().panelView();
        const int before = script->postCount();
        agent.send("how does the panel look?");
        // The picture is drawn on the message thread (poll): here, this one, which polls while the turn runs.
        for (int k = 0; k < 4000 && (agent.chatState().busy || script->postCount() < before + 3); ++k)
        {
            processor.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        agent.waitIdle();
        const auto pictureOf = [&](int post, std::string& data, std::string& about) {
            const juce::Array<juce::var> m = messagesOf(script->body(post));
            const juce::Array<juce::var> results = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            const juce::var result = results.isEmpty() ? juce::var() : results[0].getProperty("content", {});
            if (result.isString())                       // no picture: the tool's error says why
                about = result.toString().toStdString();
            const juce::Array<juce::var> content = arr(result);
            for (const juce::var& b : content)
            {
                if (str(b, "type") == "image" && str(b.getProperty("source", {}), "media_type") == "image/png")
                    data = str(b.getProperty("source", {}), "data");
                if (str(b, "type") == "text")
                    about = str(b, "text");
            }
        };
        std::string panelData, panelAbout, windowData, windowAbout;
        pictureOf(before + 1, panelData, panelAbout);
        pictureOf(before + 2, windowData, windowAbout);
        std::printf("view_panel: %s\n           %s\n", panelAbout.c_str(), windowAbout.c_str());
        // A PNG's first bytes, base64: \x89PNG\r\n\x1a\n.
        P.eq("view.panel_png", panelData.rfind("iVBORw0KGgo", 0) == 0 && panelData.size() > 2000 ? 1 : 0, 1);
        P.eq("view.panel_about", has(panelAbout, "The program's panel, in the PANEL view") ? 1 : 0, 1);
        P.eq("view.window_png", windowData.rfind("iVBORw0KGgo", 0) == 0 && windowData.size() > panelData.size() ? 1 : 0, 1);
        P.eq("view.window_about", has(windowAbout, "The whole editor") ? 1 : 0, 1);
        for (const auto& [data, name] : { std::pair<const std::string&, const char*>{ panelData, "plugin.chat.view_panel.png" },
                                          std::pair<const std::string&, const char*>{ windowData, "plugin.chat.view_window.png" } })
        {
            juce::MemoryOutputStream png;
            if (juce::Base64::convertFromBase64(png, juce::String(data)))
                juce::File(juce::String(probe::outPath(name))).replaceWithData(png.getData(), png.getDataSize());
        }
        P.eq("view.answer", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "It looks tidy." ? 1 : 0, 1);
        P.eq("view.entry", lastText(agent.chatState(), pg::ChatEntry::Kind::tool) == "Looked at the editor" ? 1 : 0, 1);
        P.eq("view.user_view_kept", processor.editorPort().panelView() == viewBefore ? 1 : 0, 1);
        // Drawn by the GPU; where there is no GPU picture, SoftRaster's, saying why: a build without FunkGui's GPU
        // layer (FP_WITH_GPU off: "this build has no GPU"), Linux ("no GPU pictures on this platform").
        if (const std::string noGpu = probe::noGpuPictures(); noGpu.empty())
            P.eq("view.gpu", has(panelAbout, "Drawn by the GPU as the user's screen draws it, shaders included")
                                 && has(windowAbout, "Drawn by the GPU") ? 1 : 0, 1);
        else
            P.eq("view.gpu", has(panelAbout, "Drawn without the GPU (" + noGpu + ")")
                                 && has(windowAbout, "Drawn without the GPU (" + noGpu + ")") ? 1 : 0, 1);

        // The fallback (SoftRaster), forced: a picture still, and the note.
        script->add(fake::Response::ok(fake::Sse().start().tool("toolu_v3", "view_panel", input({})).end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Placeholders, then.").end()));
        const int fallbackFrom = script->postCount();
        pg::picture::forceSoftRasterForTests(true);
        agent.send("and in software?");
        for (int k = 0; k < 4000 && (agent.chatState().busy || script->postCount() < fallbackFrom + 2); ++k)
        {
            processor.poll();
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        agent.waitIdle();
        pg::picture::forceSoftRasterForTests(false);
        std::string softData, softAbout;
        pictureOf(fallbackFrom + 1, softData, softAbout);
        std::printf("view_panel without the GPU: %s\n", softAbout.c_str());
        P.eq("view.fallback_png", softData.rfind("iVBORw0KGgo", 0) == 0 && softData.size() > 2000 ? 1 : 0, 1);
        P.eq("view.fallback_note", has(softAbout, "Drawn without the GPU (forced by a test): each shader shows as a striped "
                                                  "placeholder here, though the user's screen draws it") ? 1 : 0, 1);
        // Claude Desktop cancels a picture while the message thread draws it (its ask taken: pictureWaiting() false
        // again), and asks for another: that one's own, never the one given up.
        {
            pg::ChatAgent::McpResult gone, next;
            std::atomic<bool> asked{ false }, done{ false };
            std::thread desktop([&] {
                gone = agent.mcpCall("view_panel", input({ { "view", "window" } }), 7101);
                next = agent.mcpCall("view_panel", input({ { "view", "panel" } }), 7102);
                done.store(true);
            });
            std::thread cancels([&] {
                while (!asked.load() || processor.pictureWaiting())
                    std::this_thread::yield();
                agent.mcpCancel(7101);
            });
            while (!processor.pictureWaiting() && !done.load())
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            asked.store(true);
            for (int k = 0; k < 10000 && !done.load(); ++k)
            {
                processor.poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            desktop.join();
            cancels.join();
            std::printf("view_panel cancelled as it is drawn: %s\n           then: %s\n", allText(gone).c_str(), allText(next).c_str());
            P.eq("view.after_a_cancel", !next.isError && has(allText(next), "The program's panel, in the PANEL view") ? 1 : 0, 1);
        }
        // The session keeps no picture: a line in its place, and the mark that drops the thinking on load.
        const std::string saved = agent.saveState();
        P.eq("view.session_no_picture", has(saved, "iVBORw0KGgo") ? 0 : 1, 1);
        P.eq("view.session_line", has(saved, "A picture of the panel or the sound: not kept in the session") && has(saved, "pictures_cut") ? 1 : 0, 1);
    }

    // ---- PANELSTATE: view_panel's values and at, on a processor of its own --------------------------------------------
    {
        pg::Processor sp;                                     // its program and its dials stay out of the rest
        pg::ChatAgent& sa = sp.chatAgent();
        {
            pg::Draft d;
            d.files = clockProgram();
            sp.editorPort().setDraft(d);
            sp.editorPort().run(d.files);
            sp.settle();
            const pg::CompileStatus st = sp.editorPort().status();
            P.eq("panelstate.program_plays", st.ok && sp.editorPort().running() == d.files ? 1 : 0, 1);
            if (!st.ok)
                std::printf("%s\n", st.errors.c_str());
        }
        // A call of Claude Desktop's (the picture is drawn at the next poll, here): its text, and its PNG's bytes.
        const auto look = [&](const juce::var& in, std::string& png, bool& error) {
            pg::ChatAgent::McpResult r;
            std::atomic<bool> done{ false };
            std::thread desktop([&] {
                r = sa.mcpCall("view_panel", in);
                done.store(true);
            });
            for (int k = 0; k < 6000 && !done.load(); ++k)
            {
                sp.poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            desktop.join();
            png.clear();
            for (const juce::var& b : arr(r.content))
                if (str(b, "type") == "image")
                    png = str(b, "data");
            error = r.isError;
            return toolText(r);
        };
        std::string png, plain;
        bool error = false;
        const std::string none = look(input({}), plain, error);
        std::printf("view_panel, as it plays: %s\n", none.c_str());
        P.eq("panelstate.plain_says_nothing_more", !error && has(none, "the displays show the sound playing now.")
                                                       && !has(none, "The displays shown read") ? 1 : 0, 1);
        // values: a field (Shared's), a dial, the output's level and a name that is none; nothing that plays moves.
        const float gainBefore = sp.getParameters()[0]->getValue();
        const std::string valued = look(input({ { "values", input({ { "shared->clock", 12 }, { "gain", 0.9 }, { "out", -6 },
                                                                     { "zzz", 1 } }) } }),
                                        png, error);
        std::printf("view_panel, values: %s\n", valued.c_str());
        P.eq("panelstate.values_png", !error && png.rfind("iVBORw0KGgo", 0) == 0 && png != plain ? 1 : 0, 1);
        P.eq("panelstate.values_drawn", has(valued, "but shared->clock 12, gain 0.90, out -6 dBFS (as asked).") ? 1 : 0, 1);
        P.eq("panelstate.values_read", has(valued, "CLOCK 12.000") && has(valued, "OUT -6.0") ? 1 : 0, 1);
        P.eq("panelstate.values_unknown", has(valued, "No dial or field of the panel is named zzz (its fields: t, shared->clock, g).") ? 1 : 0, 1);
        P.eq("panelstate.values_nothing_moved", sp.getParameters()[0]->getValue() == gainBefore ? 1 : 0, 1);
        // A dial by an option it has not: refused in words, the picture drawn all the same.
        const std::string worded = look(input({ { "values", input({ { "gain", "loud" } }) } }), png, error);
        P.eq("panelstate.values_dial_takes_a_number", !error && has(worded, "Not drawn: gain takes a number.") && !has(worded, "No dial") ? 1 : 0, 1);

        // at: the program that plays rendered offline to its moment, a dial moving on the way (the scenario); values
        // over it.
        juce::var moves = juce::Array<juce::var>{ input({ { "dial", "gain" }, { "at", 0.1 }, { "to", 0.8 } }) };
        juce::var at = input({ { "seconds", 0.5 }, { "scenario", input({ { "automate", moves } }) } });
        if constexpr (!pg::product::kIsInstrument)
            at.getDynamicObject()->setProperty("input", "sine");
        const std::string moment = look(input({ { "at", at } }), png, error);
        std::printf("view_panel, at: %s\n", moment.c_str());
        {
            juce::MemoryOutputStream out;
            if (juce::Base64::convertFromBase64(out, juce::String(png)))
                juce::File(juce::String(probe::outPath("plugin.chat.view_panel.at.png"))).replaceWithData(out.getData(), out.getDataSize());
        }
        P.eq("panelstate.at_png", !error && png.rfind("iVBORw0KGgo", 0) == 0 ? 1 : 0, 1);
        P.eq("panelstate.at_said", has(moment, "the displays and the dials show the state 0.50 s into an offline render of the "
                                               "program that plays (")
                                       && has(moment, "nothing that plays changed)") ? 1 : 0, 1);
        // The fields at 0.5 s: the instance's seconds and Shared's clock (an instrument's from its note at 0), the
        // gain the move left.
        P.eq("panelstate.at_fields", has(moment, "T 0.500") && has(moment, "CLOCK 0.500") && has(moment, "G 0.80") ? 1 : 0, 1);
        P.eq("panelstate.at_nothing_moved", sp.getParameters()[0]->getValue() == gainBefore ? 1 : 0, 1);
        const std::string over = look(input({ { "at", input({ { "seconds", 1.25 } }) }, { "values", input({ { "t", 7 } }) } }), png, error);
        std::printf("view_panel, at and values: %s\n", over.c_str());
        P.eq("panelstate.values_over_at", has(over, "1.25 s into") && has(over, ", and t 7 (as asked).") && has(over, "T 7.000")
                                              && has(over, "CLOCK 1.250") ? 1 : 0, 1);
        // A moment past the render's end: it goes on, silent, to it.
        const std::string later = look(input({ { "at", input({ { "seconds", 4 } }) } }), png, error);
        P.eq("panelstate.at_past_the_end", !error && has(later, "4.00 s into") && has(later, "T 4.000") ? 1 : 0, 1);
        // A moment in the first host block, metered from the first sample: the effect's impulse at 0 (0.5 at the gain's
        // 0.5), the synth's note.
        juce::var soon = input({ { "seconds", 0.004 } });
        if constexpr (!pg::product::kIsInstrument)
            soon.getDynamicObject()->setProperty("input", "impulse");
        const std::string first = look(input({ { "at", soon } }), png, error);
        std::printf("view_panel, at 4 ms: %s\n", first.c_str());
        P.eq("panelstate.at_first_block_metered", !error && has(first, "0.00 s into") && has(first, "OUT -") && !has(first, "OUT -INF")
                                                      && (pg::product::kIsInstrument || has(first, "OUT -12.0")) ? 1 : 0, 1);
        // Refused, with no picture: no seconds, too late a moment, values not an object.
        const std::string noSeconds = look(input({ { "at", input({ { "notes", juce::Array<juce::var>{ 60 } } }) } }), png, error);
        P.eq("panelstate.at_needs_seconds", error && png.empty() && has(noSeconds, "at needs seconds") ? 1 : 0, 1);
        look(input({ { "at", input({ { "seconds", 25 } }) } }), png, error);
        P.eq("panelstate.at_at_most_20", error && png.empty() ? 1 : 0, 1);
        const std::string notObject = look(input({ { "values", 3 } }), png, error);
        P.eq("panelstate.values_an_object", error && has(notObject, "values is an object") ? 1 : 0, 1);
        juce::var edits = juce::Array<juce::var>{ input({ { "name", pg::kProgramName }, { "old_text", "t += n * inv;" },
                                                          { "new_text", "t += 2 * n * inv;" } }) };
        const std::string trial = look(input({ { "at", input({ { "seconds", 0.5 }, { "try_edits", edits } }) } }), png, error);
        P.eq("panelstate.at_no_trial_edits", error && png.empty() && has(trial, "try a change with view_sound") ? 1 : 0, 1);
        // dials_from, as view_sound reads it: the dials as they are (the gain moved), else the defaults, said first; a
        // snapshot, a window and base_hz refused.
        sp.getParameters()[0]->setValueNotifyingHost(pg::normOf(sp.control(0), 0.9f));
        sp.poll();
        const std::string asTheyAre = look(input({ { "at", input({ { "seconds", 0.5 } }) } }), png, error);
        P.eq("panelstate.at_current_dials", !error && has(asTheyAre, "G 0.90") && !has(asTheyAre, "at their defaults") ? 1 : 0, 1);
        const std::string byDefault = look(input({ { "at", input({ { "seconds", 0.5 }, { "dials_from", "defaults" } }) } }), png, error);
        std::printf("view_panel, at with dials_from defaults: %s\n", byDefault.c_str());
        P.eq("panelstate.at_dials_from_defaults", !error && byDefault.rfind("The dials not named are at their defaults.\nThe program's panel", 0) == 0
                                                      && has(byDefault, "G 0.50") ? 1 : 0, 1);
        const std::string snapshot = look(input({ { "at", input({ { "seconds", 0.5 }, { "dials_from", "snapshot" } }) } }), png, error);
        P.eq("panelstate.at_no_snapshot", error && png.empty() && has(snapshot, "at: dials_from is current") ? 1 : 0, 1);
        const std::string windowed = look(input({ { "at", input({ { "seconds", 0.5 }, { "window", input({ { "from", 0.2 }, { "to", 0.4 } }) } }) } }),
                                          png, error);
        P.eq("panelstate.at_no_window", error && png.empty() && has(windowed, "at takes no from_seconds, to_seconds or window") ? 1 : 0, 1);
        const std::string based = look(input({ { "at", input({ { "seconds", 0.5 }, { "base_hz", 110 } }) } }), png, error);
        P.eq("panelstate.at_no_base_hz", error && png.empty() && has(based, "at takes no base_hz") ? 1 : 0, 1);
        // The tools of one reply run back to back: `first`, then view_panel, before the message thread has polled.
        const auto lookAfter = [&](const std::function<void()>& before, std::string& picture) {
            pg::ChatAgent::McpResult r;
            std::atomic<bool> asked{ false }, done{ false };
            std::thread desktop([&] {
                before();
                asked.store(true);
                r = sa.mcpCall("view_panel", input({}));
                done.store(true);
            });
            while (!asked.load())
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            std::this_thread::sleep_for(std::chrono::milliseconds(150));   // the picture is asked for
            for (int k = 0; k < 6000 && !done.load(); ++k)
            {
                sp.poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            desktop.join();
            picture.clear();
            for (const juce::var& b : arr(r.content))
                if (str(b, "type") == "image")
                    picture = str(b, "data");
        };
        std::string right, again;
        look(input({}), plain, error);
        lookAfter([&] { (void)sa.mcpCall("set_dial", input({ { "name", "gain" }, { "value", 0.1 } })); }, right);
        look(input({}), again, error);
        P.eq("panelstate.after_set_dial", !right.empty() && right == again && right != plain ? 1 : 0, 1);
        pg::Sources wider = clockProgram();
        const std::string gainLine = "    param float gain [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n";
        wider[0].text.replace(wider[0].text.find(gainLine), gainLine.size(),
                              "    param float gain [[fminus::range(0, 4)]] [[fminus::default(0.5)]];\n"
                              "    param float air [[fminus::range(0, 1)]] [[fminus::default(0.9)]];\n");
        wider[1].text.replace(wider[1].text.find("knob gain\n"), 10, "knob gain\n        knob air\n");
        plain = again;
        lookAfter([&] {
            pg::Draft d;
            d.files = wider;
            sp.editorPort().setDraft(d);
            (void)sa.mcpCall("run_program", input({}));
        }, right);
        look(input({}), again, error);
        P.eq("panelstate.after_run_program", sp.editorPort().running() == wider && !right.empty() && right == again && right != plain ? 1 : 0, 1);
        // A host's NaN on the dial: the last good value plays, and is what the tools say and render with.
        sp.getParameters()[0]->setValueNotifyingHost(pg::normOf(sp.control(0), 0.25f));
        sp.poll();
        sp.getParameters()[0]->setValueNotifyingHost(std::numeric_limits<float>::quiet_NaN());
        sp.poll();
        const std::string nan = toolText(sa.mcpCall("get_status", input({})));
        const std::string nanAt = look(input({ { "at", input({ { "seconds", 0.5 } }) } }), png, error);
        P.eq("panelstate.nan_last_good", has(nan, "now 0.25") && !error && has(nanAt, "G 0.25") ? 1 : 0, 1);
    }

    // ---- CIRCUIT ---------------------------------------------------------------------------------------------------------
    {
        const std::string screamer = cir::written(pg::findLibraryFile("screamer.cir")->source);
        const std::string tone = cir::written(pg::findLibraryFile("diodetone.cir")->source);
        const pg::Draft saved = processor.editorPort().draft();   // given back after (COMPACT reads its program.fm)
        pg::Draft dc;
        dc.files = { saved.files.front(), { "pedal.cir", screamer }, { "tone.cir", tone } };
        dc.active = 1;
        processor.editorPort().setDraft(dc);
        pg::ui::Panel panel(processor.ports(), processor.editorPort());
        funkgui::HeadlessHost host(panel, 0, 1.0f);
        host.settle();
        panel.setSchematic(true);
        host.settle();
        pg::ui::SchematicView& v = panel.schematic();
        const auto fileText = [&](const std::string& file) {
            for (const pg::SourceFile& f : processor.editorPort().draft().files)
                if (f.name == file)
                    return f.text;
            return std::string();
        };
        // what apply makes of the file's text now (with the session pins the view published)
        const auto expected = [&](const std::string& file, const std::vector<std::string>& lines) {
            const std::string text = fileText(file);
            const cir::SessionPins pins = cir::readLayout(processor.editorPort().schematicPins(file));
            std::vector<cir::Op> ops;
            for (const std::string& l : lines)
            {
                std::string unread;
                if (const std::optional<cir::Op> op = cir::parseOp(l, unread))
                    ops.push_back(*op);
            }
            return cir::apply(text, cir::reconcile(text, pins), ops, pins).text;
        };
        // A turn that calls edit_circuit once; the editor ticks until the draft's change is merged into its tab, and the
        // flash of `part` is read then.
        struct Turn
        {
            std::string result;
            bool error = false;
            bool merged = false;
            float flash = 0.0f;
            std::string before, after;                   // the tab's text
        };
        const auto drawTurn = [&](const std::string& id, const std::string& file, const std::vector<std::string>& lines, const std::string& part) {
            juce::Array<juce::var> ops;
            for (const std::string& l : lines)
                ops.add(juce::String(l));
            script->add(fake::Response::ok(fake::Sse().start().tool(id, "edit_circuit", input({ { "name", juce::String(file) }, { "ops", juce::var(ops) } })).end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("Drawn.").end()));
            Turn t;
            host.tick(45);                               // the last turn's flashes over (0.6 s)
            t.before = panel.editor().text();
            const int from = script->postCount();
            agent.send("change the circuit");
            for (int k = 0; k < 4000 && (agent.chatState().busy || script->postCount() < from + 2); ++k)
            {
                processor.poll();
                if (!t.merged)
                {
                    host.tick(1);
                    if (panel.editor().text() != t.before)
                    {
                        t.merged = true;
                        (void)v.drawing();               // the view reconciles the merged text (its next frame would)
                        t.flash = part.empty() ? 0.0f : v.flashOf(part);
                    }
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            agent.waitIdle();
            processor.poll();
            host.tick(1);
            t.after = panel.editor().text();
            if (!t.merged && t.after != t.before)        // the turn ended between two of the loop's looks: merged now
            {
                t.merged = true;
                (void)v.drawing();
                t.flash = part.empty() ? 0.0f : v.flashOf(part);
            }
            const juce::Array<juce::var> m = messagesOf(script->body(from + 1));
            const juce::Array<juce::var> results = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            if (!results.isEmpty())
            {
                t.result = str(results[0], "content");
                t.error = static_cast<bool>(results[0].getProperty("is_error", false));
            }
            return t;
        };
        P.eq("circuit.shown", panel.schematicShown() && v.file() == "pedal.cir" ? 1 : 0, 1);
        // each command, one undo step in the editor, the parts it changed flashing
        struct Step
        {
            const char* part;
            std::vector<std::string> ops;
        };
        const std::vector<Step> steps = {
            { "R12", { "add R12 o2 0 100k at 64,8 r90" } },
            { "C8", { "add C8 out 0 10n" } },
            { "R12", { "place R12 68,10 r90" } },
            { "R11", { "connect C8.1 o1" } },   // o1 joins out (the .output's name kept): R11's and C7's tokens change
            { "C8", { "disconnect C8.1" } },
            { "R4", { "set R4 10k" } },
            { "R40", { "rename R4 R40", "rename z1 zz" } },
            { "", { "delete R12 C8" } },
            { "R11", { "layout R11" } },
        };
        int exact = 0, undone = 0, flashed = 0;
        std::string firstResult;
        for (std::size_t k = 0; k < steps.size(); ++k)
        {
            const std::string want = expected("pedal.cir", steps[k].ops);
            const Turn t = drawTurn("toolu_c" + std::to_string(k), "pedal.cir", steps[k].ops, steps[k].part);
            if (k == 0)
                firstResult = t.result;
            const bool same = !t.error && t.merged && t.after == want && fileText("pedal.cir") == want;
            exact += same ? 1 : 0;
            funkgui::TextEditor& ed = panel.editor();
            const bool back = ed.undo() && ed.text() == t.before;
            const bool again = ed.redo() && ed.text() == want;
            undone += back && again ? 1 : 0;
            host.tick(1);
            flashed += steps[k].part[0] == '\0' || t.flash > 0.0f ? 1 : 0;
            if (steps[k].part[0] != '\0' && !(t.flash > 0.0f))
                std::printf("edit_circuit %s: %s did not flash\n", steps[k].ops[0].c_str(), steps[k].part);
            if (!same || !(back && again))
                std::printf("edit_circuit %s: merged %d, error %d, same %d, undo %d\n%s\n", steps[k].ops[0].c_str(), t.merged ? 1 : 0,
                            t.error ? 1 : 0, t.after == want ? 1 : 0, back && again ? 1 : 0, t.result.c_str());
        }
        std::printf("edit_circuit's result, an add:\n%s\n", firstResult.c_str());
        P.eq("circuit.ops_exact", exact, static_cast<int64_t>(steps.size()));
        P.eq("circuit.one_undo_step", undone, static_cast<int64_t>(steps.size()));
        P.eq("circuit.parts_flash", flashed, static_cast<int64_t>(steps.size()));
        P.eq("circuit.result_says", has(firstResult, "Edited pedal.cir: 1 command, one step the user can undo; version ")
                                        && has(firstResult, "- added R12 at 64,8 r90 on o2, 0") && has(firstResult, "+ R12 o2 0 100k")
                                        && has(firstResult, "The circuit compiler on the new text") ? 1 : 0, 1);
        P.eq("circuit.entry", lastText(agent.chatState(), pg::ChatEntry::Kind::tool) == "drew pedal.cir (1 change)" ? 1 : 0, 1);
        {
            // the add without at: placed beside what it connects to, with its part line
            const std::string text = fileText("pedal.cir");
            const std::string want = expected("pedal.cir", { "add C9 v3 0 1n" });
            const Turn t = drawTurn("toolu_c_add", "pedal.cir", { "add C9 v3 0 1n" }, "C9");
            P.eq("circuit.add_placed", t.after == want && has(t.after, "\n*@ part C9 ") && has(t.result, "- added C9 at ") ? 1 : 0, 1);
            panel.editor().undo();
            host.tick(2);
        }
        {
            // one bad command among good ones: nothing changes, and it is named
            const std::string text = fileText("pedal.cir");
            const Turn t = drawTurn("toolu_c_bad", "pedal.cir", { "set R7 2k", "connect R99.1 n1", "set R9 2k" }, "");
            std::printf("a bad command: %s\n", t.result.c_str());
            P.eq("circuit.bad_op_names_it", t.error && has(t.result, "op 2 (connect R99.1 n1): there is no part R99") && has(t.result, "Nothing was changed")
                                                && fileText("pedal.cir") == text && !t.merged ? 1 : 0, 1);
            const Turn u = drawTurn("toolu_c_parse", "pedal.cir", { "set R7 2k", "frobnicate R7" }, "");
            P.eq("circuit.bad_parse_names_it", u.error && has(u.result, "op 2 (frobnicate R7): unknown command") && fileText("pedal.cir") == text ? 1 : 0, 1);
        }
        {
            // the session pins: the view publishes the place it drew for a part without a part line; Claude's block keeps it
            std::string text = panel.editor().text();
            const std::size_t at = text.find("*@ part R11 ");
            if (at != std::string::npos)
                text.erase(at, text.find('\n', at) + 1 - at);
            panel.editor().setText(text);
            host.tick(2);
            const cir::Part* r11 = nullptr;
            const int i = v.drawing().part("R11");
            if (i >= 0)
                r11 = &v.drawing().parts[static_cast<std::size_t>(i)];
            const std::string published = processor.editorPort().schematicPins("pedal.cir");
            std::printf("the view's session pins: %s", published.c_str());
            P.eq("circuit.pins_published", r11 != nullptr && published == "*@ part R11 " + std::to_string(r11->origin.x) + ","
                                                                   + std::to_string(r11->origin.y)
                                                                   + (r11->orient == cir::Orient::r0 ? std::string() : std::string(" ") + cir::orientName(r11->orient))
                                                                   + "\n" ? 1 : 0, 1);
            // the place the user's view drew (planted here away from where placement would put it), kept by Claude's write
            processor.editorPort().setSchematicPins("pedal.cir", "*@ part R11 70,-14\n");
            const Turn t = drawTurn("toolu_c_pins", "pedal.cir", { "set R7 1.2k" }, "R7");
            P.eq("circuit.pins_kept", !t.error && has(t.after, "\n*@ part R11 70,-14\n") && has(t.after, "R7     v2  t1  1.2k") ? 1 : 0, 1);
        }
        {
            // a netlist with no *@ lines at all: the view lays it out and publishes its terminals' places with its
            // parts', so Claude's block and picture put the input and the output where the user sees them
            const std::string drawn = panel.editor().text();
            const std::string bare = cir::stripLayout(drawn);
            panel.editor().setText(bare);
            host.tick(2);
            const cir::Drawing seen = v.drawing();
            const std::string published = processor.editorPort().schematicPins("pedal.cir");
            const cir::Drawing theirs = cir::reconcile(bare, cir::readLayout(published));
            int same = 0;
            for (const cir::Part& q : seen.parts)
            {
                const int i = theirs.part(q.name);
                same += i >= 0 && theirs.parts[static_cast<std::size_t>(i)].origin == q.origin && theirs.parts[static_cast<std::size_t>(i)].orient == q.orient ? 1 : 0;
            }
            const cir::Part* in = nullptr;
            const cir::Part* out = nullptr;
            for (const cir::Part& q : seen.parts)
            {
                if (q.kind == cir::Kind::Input)
                    in = &q;
                if (q.kind == cir::Kind::Output)
                    out = &q;
            }
            const auto at = [](const cir::Part* q) { return q == nullptr ? std::string("?") : std::to_string(q->origin.x) + "," + std::to_string(q->origin.y); };
            P.eq("circuit.pins_terminals", in != nullptr && out != nullptr && has(published, "*@ input " + in->name + " " + at(in) + "\n")
                                               && has(published, "*@ output " + out->name + " " + at(out) + "\n") ? 1 : 0, 1);
            P.eq("circuit.pins_whole_drawing", same, static_cast<int64_t>(seen.parts.size()));
            const Turn t = drawTurn("toolu_c_bare", "pedal.cir", { "set R7 1.5k" }, "R7");
            P.eq("circuit.terminals_kept", !t.error && in != nullptr && out != nullptr && has(t.after, "\n*@ input " + in->name + " " + at(in) + "\n")
                                               && has(t.after, "\n*@ output " + out->name + " " + at(out) + "\n") ? 1 : 0, 1);
            panel.editor().setText(drawn);               // the drawing as it was, for the rows after
            host.tick(2);
        }
        {
            // a gesture planted between the read and the write: never overwritten, the commands run again on it
            const std::string planted = [&] {
                std::string x = fileText("pedal.cir");
                const std::size_t at = x.find("R8     t1  0   10k");
                if (at != std::string::npos)
                    x.replace(at, 18, "R8     t1  0   12k");
                return x;
            }();
            int planting = 1;
            agent.setCircuitWriteHookForTests([&](int attempt) {
                if (planting <= 0)
                    return;
                --planting;
                pg::Draft d = processor.editorPort().draft();
                for (pg::SourceFile& f : d.files)
                    if (f.name == "pedal.cir")
                        f.text = attempt == 0 ? planted : planted + "* the user again\n";
                processor.editorPort().setDraft(d);
            });
            cir::SessionPins pins = cir::readLayout(processor.editorPort().schematicPins("pedal.cir"));
            std::string unread;
            const std::vector<cir::Op> ops{ *cir::parseOp("set R9 2.2k", unread) };
            const std::string want = cir::apply(planted, cir::reconcile(planted, pins), ops, pins).text;
            const Turn t = drawTurn("toolu_c_clash", "pedal.cir", { "set R9 2.2k" }, "R9");
            P.eq("circuit.clash_reapplied", !t.error && fileText("pedal.cir") == want && has(want, "R8     t1  0   12k")
                                                && has(want, "R9     v3  tn  2.2k") && t.after == want ? 1 : 0, 1);
            planting = 2;
            const Turn u = drawTurn("toolu_c_clash2", "pedal.cir", { "set R9 3.3k" }, "");
            std::printf("two clashes: %s\n", u.result.c_str());
            P.eq("circuit.clash_twice_fails", u.error && u.result == "pedal.cir changed while drawing: try again"
                                                  && has(fileText("pedal.cir"), "* the user again\n") && !has(fileText("pedal.cir"), "3.3k") ? 1 : 0, 1);
            agent.setCircuitWriteHookForTests({});
        }
        {
            // a gesture in the view that no frame has synced yet, made while the tool writes: the view gives the files
            // to the processor at once, so Claude's conditional write sees it and runs its commands again on it
            std::atomic<int> stage{ 0 };
            agent.setCircuitWriteHookForTests([&](int attempt) {
                if (attempt != 0)
                    return;
                stage.store(1);
                for (int k = 0; k < 5000 && stage.load() != 2; ++k)
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
            });
            script->add(fake::Response::ok(fake::Sse().start().tool("toolu_c_race", "edit_circuit", input({ { "name", "pedal.cir" }, { "ops", juce::var(juce::Array<juce::var>{ juce::String("set R9 4.7k") }) } })).end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("Drawn.").end()));
            host.tick(45);
            const std::string before = panel.editor().text();
            agent.send("change the circuit");
            for (int k = 0; k < 4000 && stage.load() != 1; ++k)
            {
                processor.poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            // the user nudges R8, no frame after it (Panel::refresh has not run)
            v.selectPart("R8", false);
            bool nudged = false;
            for (const cir::Pt d : { cir::Pt{ 0, -1 }, cir::Pt{ 0, 1 }, cir::Pt{ -1, 0 }, cir::Pt{ 1, 0 } })
                if (!nudged && v.nudge(d.x, d.y))
                    nudged = panel.editor().text() != before;
            const std::string gestured = panel.editor().text();
            const cir::SessionPins pins = cir::readLayout(processor.editorPort().schematicPins("pedal.cir"));
            std::string unread;
            const std::vector<cir::Op> ops{ *cir::parseOp("set R9 4.7k", unread) };
            const std::string want = cir::apply(gestured, cir::reconcile(gestured, pins), ops, pins).text;
            stage.store(2);
            agent.waitIdle();
            processor.poll();
            host.tick(2);
            std::printf("a gesture no frame synced, nudged %d: %s\n", nudged ? 1 : 0, panel.editor().text() == want ? "kept" : "lost");
            P.eq("circuit.unsynced_gesture_kept", nudged && stage.load() == 2 && panel.editor().text() == want && fileText("pedal.cir") == want
                                                      && has(want, "R9     v3  tn  4.7k") ? 1 : 0, 1);
            agent.setCircuitWriteHookForTests({});
            panel.editor().setText(before);              // the netlist as it was, for the rows after
            host.tick(2);
        }
        {
            // generate()'s messages for the new text: an error and a warning
            const Turn t = drawTurn("toolu_c_err", "pedal.cir", { "set R7 0", "set R10 1M" }, "R7");
            std::printf("generate's messages:\n%s\n", t.result.c_str());
            P.eq("circuit.result_errors", !t.error && has(t.result, "error: R7's value is 0") && has(t.result, "'1M' is 1 milliohm in SPICE") ? 1 : 0, 1);
            const bool longText = t.after.size() > 4000;
            P.eq("circuit.long_not_whole", longText == !has(t.result, "Its whole text now:") ? 1 : 0, 1);
            panel.editor().undo();
            host.tick(2);
        }
        {
            // a short netlist: its whole text, and seen (the next plugin_state names it unchanged)
            {
                const funkgui::Point tab = panel.centreOfTab(2);
                host.click(tab.x, tab.y);
                host.tick(2);
            }
            const Turn t = drawTurn("toolu_c_tone", "tone.cir", { "set R1 3.3k" }, "R1");
            const std::string text = fileText("tone.cir");
            script->add(fake::Response::ok(fake::Sse().start().text("Seen.").end()));
            agent.send("and the tone circuit?");
            agent.waitIdle();
            const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
            std::string state;
            for (const auto& b : arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {})))
                if (str(b, "text").rfind("<plugin_state>", 0) == 0)
                    state = str(b, "text");
            P.eq("circuit.short_whole", !t.error && text.size() <= 4000 && has(t.result, "Its whole text now:\n" + text) ? 1 : 0, 1);
            P.eq("circuit.short_seen", has(state, "<file name=\"tone.cir\" lines=") && !has(state, "<file name=\"tone.cir\">") ? 1 : 0, 1);
        }
        {
            // write_file of a netlist without its *@ lines: the old drawing kept, and said
            const std::string old = fileText("tone.cir");
            std::string block;
            int count = 0;
            for (std::size_t at = 0; at < old.size();)
            {
                const std::size_t end = std::min(old.find('\n', at), old.size());
                const std::string line = old.substr(at, end - at);
                if (cir::isLayoutLine(line))
                {
                    block += line + "\n";
                    ++count;
                }
                at = end + 1;
            }
            const std::string bare = cir::stripLayout(old);
            const pg::ChatAgent::McpResult w = agent.mcpCall("write_file", input({ { "name", "tone.cir" }, { "content", juce::String(bare) } }));
            std::string said;
            for (const auto& b : arr(w.content))
                said += str(b, "text");
            std::printf("write_file, a netlist without its drawing: %s\n", said.c_str());
            P.eq("circuit.write_keeps_drawing", !w.isError && fileText("tone.cir") == cir::withBlock(bare, block) && count > 3
                                                    && has(said, "Kept the drawing's " + std::to_string(count) + " *@ lines; send edit_circuit 'layout' to redraw it.") ? 1 : 0, 1);
            host.tick(2);                                // the write merged (its tab shown), then pedal.cir's again
            {
                const funkgui::Point tab = panel.centreOfTab(1);
                host.click(tab.x, tab.y);
                host.tick(2);
            }
        }
        {
            // view_panel's schematic: a PNG at 100 %, every part labelled, the text's places and pins the drawing's
            const bool view = processor.editorPort().panelView();
            const std::vector<pg::FileView> views = processor.editorPort().fileViews();
            const int active = processor.editorPort().draft().active;
            const float zoom = v.zoom();
            script->add(fake::Response::ok(fake::Sse().start().tool("toolu_c_view", "view_panel", input({ { "view", "schematic" }, { "name", "pedal.cir" } })).end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("I see it.").end()));
            const int from = script->postCount();
            agent.send("look at the circuit");
            for (int k = 0; k < 4000 && (agent.chatState().busy || script->postCount() < from + 2); ++k)
            {
                processor.poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            agent.waitIdle();
            const juce::Array<juce::var> m = messagesOf(script->body(from + 1));
            const juce::Array<juce::var> results = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            const juce::Array<juce::var> content = arr(results.isEmpty() ? juce::var() : results[0].getProperty("content", {}));
            std::string data, about;
            for (const juce::var& b : content)
            {
                if (str(b, "type") == "image")
                    data = str(b.getProperty("source", {}), "data");
                if (str(b, "type") == "text")
                    about = str(b, "text");
            }
            std::printf("view_panel schematic:\n%s\n", about.c_str());
            const std::string text = fileText("pedal.cir");
            const cir::Drawing d = cir::reconcile(text, cir::readLayout(processor.editorPort().schematicPins("pedal.cir")));
            const cir::Layout lay = cir::readLayout(text);
            int placesMatch = 0, pinsMatch = 0, pinsAll = 0, elements = 0;
            for (const cir::PartLine& l : lay.parts)
                placesMatch += has(about, "- " + l.name + " at " + std::to_string(l.at.x) + "," + std::to_string(l.at.y) + " "
                                              + cir::orientName(l.orient) + ": ") ? 1 : 0;
            for (const cir::Part& q : d.parts)
            {
                elements += q.element >= 0 ? 1 : 0;
                for (const cir::PinAt& pin : q.pins)
                {
                    ++pinsAll;
                    const std::string net = pin.net >= 0 ? d.nets[static_cast<std::size_t>(pin.net)].name : std::string("nothing");
                    pinsMatch += has(about, (pin.name.empty() ? std::string("pin") : pin.name) + " " + std::to_string(pin.at.x) + ","
                                                + std::to_string(pin.at.y) + " (" + net + ")") ? 1 : 0;
                }
            }
            const cir::Box b = d.bounds();
            const int wantW = (b.x1 - b.x0 + 10) * 10;
            P.eq("circuit.view_png", data.rfind("iVBORw0KGgo", 0) == 0 && data.size() > 2000 ? 1 : 0, 1);
            P.eq("circuit.view_100", has(about, "at 100 % (10 px a grid unit), " + std::to_string(wantW) + " x ") ? 1 : 0, 1);
            P.eq("circuit.view_labels", has(about, "(" + std::to_string(elements) + " parts labelled)") ? 1 : 0, 1);
            P.eq("circuit.view_places", placesMatch, static_cast<int64_t>(lay.parts.size()));
            P.eq("circuit.view_pins", pinsMatch, pinsAll);
            P.eq("circuit.view_kept", processor.editorPort().panelView() == view && processor.editorPort().fileViews() == views
                                          && processor.editorPort().draft().active == active && panel.schematicShown() && v.zoom() == zoom ? 1 : 0, 1);
            P.eq("circuit.view_entry", lastText(agent.chatState(), pg::ChatEntry::Kind::tool) == "Looked at the schematic of pedal.cir" ? 1 : 0, 1);
            juce::MemoryOutputStream png;
            if (juce::Base64::convertFromBase64(png, juce::String(data)))
                juce::File(juce::String(probe::outPath("plugin.chat.view_schematic.png"))).replaceWithData(png.getData(), png.getDataSize());
        }
        {
            // A long netlist (past 4,000 bytes: no whole text in the result) is seen after an edit whose every changed
            // line the result lists, as an edit_file's is, when the chat's Claude had seen the text it edited: the next
            // state names it unchanged. Not when more lines changed than the result shows, nor when the user's edit
            // came between the tool's read and its write (the commands ran again on a text Claude never saw).
            std::string longText = "* long.cir: thirty-one resistors on one net, and a long note\n.input u in\n.output vout a\nR0 in a 1k\n";
            for (int k = 1; k <= 31; ++k)
                longText += "R" + std::to_string(k) + " a 0 100k\n";
            for (int k = 1; k <= 40; ++k)
                longText += "* the note's line " + std::to_string(k) + ", long enough that the netlist runs well past four thousand bytes\n";
            longText += ".end\n";
            pg::Draft ld = processor.editorPort().draft();
            ld.files.push_back({ "long.cir", longText });
            processor.editorPort().setDraft(ld);
            host.tick(2);
            const auto stateAfter = [&](const char* message) {
                script->add(fake::Response::ok(fake::Sse().start().text("Seen.").end()));
                agent.send(message);
                agent.waitIdle();
                const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
                std::string state;
                for (const auto& b : arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {})))
                    if (str(b, "text").rfind("<plugin_state>", 0) == 0)
                        state = str(b, "text");
                return state;
            };
            const auto named = [](const std::string& state) { return has(state, "<file name=\"long.cir\" lines=\""); };
            const auto whole = [](const std::string& state) { return has(state, "<file name=\"long.cir\">\n"); };
            const Turn t = drawTurn("toolu_c_long", "long.cir", { "set R1 47k" }, "");
            const std::string after = stateAfter("and now?");
            std::printf("a long netlist edited: %s\n", t.result.substr(0, t.result.find('\n')).c_str());
            P.eq("circuit.long_seen", !t.error && fileText("long.cir").size() > 4000 && has(t.result, " bytes: read_file shows it whole.)")
                                          && has(t.result, "47k") && !has(t.result, " more)\n") && named(after) && !whole(after) ? 1 : 0, 1);
            const Turn many = drawTurn("toolu_c_long_many", "long.cir", { "rename a b" }, "");
            const std::string afterMany = stateAfter("and the net?");
            std::printf("a long netlist, a net renamed: %s\n", many.result.substr(0, many.result.find('\n')).c_str());
            P.eq("circuit.long_many_unseen", !many.error && has(many.result, " more)\n") && has(fileText("long.cir"), " b 0 100k")
                                                 && whole(afterMany) ? 1 : 0, 1);
            agent.setCircuitWriteHookForTests([&](int attempt) {
                if (attempt != 0)
                    return;
                pg::Draft d = processor.editorPort().draft();
                for (pg::SourceFile& f : d.files)
                    if (f.name == "long.cir")
                        f.text.insert(f.text.find(".end"), "* the user's line\n");
                processor.editorPort().setDraft(d);
            });
            const Turn clash = drawTurn("toolu_c_long_clash", "long.cir", { "set R2 47k" }, "");
            agent.setCircuitWriteHookForTests({});
            const std::string afterClash = stateAfter("and the user's line?");
            P.eq("circuit.long_clash_unseen", !clash.error && !has(clash.result, " more)\n") && has(fileText("long.cir"), "* the user's line\n")
                                                  && whole(afterClash) && has(afterClash, "* the user's line\n") ? 1 : 0, 1);
            pg::Draft back = processor.editorPort().draft();
            back.files.erase(std::remove_if(back.files.begin(), back.files.end(), [](const pg::SourceFile& f) { return f.name == "long.cir"; }),
                             back.files.end());
            back.active = std::min(back.active, static_cast<int>(back.files.size()) - 1);
            processor.editorPort().setDraft(back);
            host.tick(2);
        }
        processor.editorPort().setDraft(saved);
    }

    // ---- FILES -------------------------------------------------------------------------------------------------------------
    {
        const pg::Draft saved = processor.editorPort().draft();
        std::string notes, other = "// other.fm\nfloat other(float x) { return x; }\n";
        for (int i = 1; i <= 12; ++i)
            notes += "float v" + std::to_string(i) + "(float x) { return x * " + std::to_string(i) + ".0f; }\n";
        const auto lineOf = [&](int n) {
            std::size_t at = 0;
            for (int k = 1; k < n; ++k)
                at = notes.find('\n', at) + 1;
            return notes.substr(at, notes.find('\n', at) - at);
        };
        pg::Draft fd;
        fd.files = { saved.files.front(), { "notes.fm", notes }, { "other.fm", other } };
        fd.active = 1;
        processor.editorPort().setDraft(fd);
        pg::ui::Panel panel(processor.ports(), processor.editorPort());
        funkgui::HeadlessHost host(panel, 0, 1.0f);
        host.settle();
        const auto fileText = [&](const std::string& name) {
            for (const pg::SourceFile& f : processor.editorPort().draft().files)
                if (f.name == name)
                    return f.text;
            return std::string();
        };
        const auto call = [&](const char* tool, const juce::var& in) {
            const pg::ChatAgent::McpResult r = agent.mcpCall(tool, in);
            processor.poll();
            for (int k = 0; k < 40 && panel.editor().text() != fileText("notes.fm"); ++k)
                host.tick(1);                                 // the editor merges what was written
            return r;
        };

        // read_file by lines: exactly those, numbered, after the file's line count and version.
        const std::string range = toolText(call("read_file", input({ { "name", "notes.fm" }, { "from", 4 }, { "lines", 3 } })));
        std::printf("read_file from 4, 3 lines:\n%s", range.c_str());
        const std::string version = versionIn(range);
        P.eq("files.read_lines", range == "notes.fm: 12 lines, version " + version + "; lines 4 to 6:\n4\t" + lineOf(4) + "\n5\t" + lineOf(5)
                                              + "\n6\t" + lineOf(6) + "\n" && version.size() == 8 ? 1 : 0, 1);
        const std::string tail = toolText(call("read_file", input({ { "name", "notes.fm" }, { "from", 11 } })));
        P.eq("files.read_to_the_end", has(tail, "; lines 11 to 12:\n11\t") && has(tail, "\n12\t" + lineOf(12) + "\n") ? 1 : 0, 1);
        const pg::ChatAgent::McpResult past = call("read_file", input({ { "name", "notes.fm" }, { "from", 13 } }));
        P.eq("files.read_past_the_end", past.isError && has(toolText(past), "notes.fm has 12 lines: from is 1 to 12") ? 1 : 0, 1);
        // Numbers past an int's range: the range clamped to the file, or refused.
        const std::string huge = toolText(call("read_file", input({ { "name", "notes.fm" }, { "from", 11 }, { "lines", 2147483647 } })));
        const std::string vast = toolText(call("read_file", input({ { "name", "notes.fm" }, { "from", 12 }, { "lines", 3.0e9 } })));
        const pg::ChatAgent::McpResult far = call("read_file", input({ { "name", "notes.fm" }, { "from", 1.0e10 } }));
        P.eq("files.read_huge_numbers", has(huge, "; lines 11 to 12:\n11\t") && has(vast, "; lines 12 to 12:\n12\t") && far.isError
                                            && has(toolText(far), "notes.fm has 12 lines: from is 1 to 12") ? 1 : 0, 1);
        // find: the lines that hold it, numbered, two around each (groups apart by "--").
        const std::string one = toolText(call("read_file", input({ { "name", "notes.fm" }, { "find", "v7(" } })));
        const std::string four = toolText(call("read_file", input({ { "name", "notes.fm" }, { "find", "return x * 1" } })));
        std::printf("find v7(:\n%s\nfind \"return x * 1\":\n%s", one.c_str(), four.c_str());
        P.eq("files.find_one", has(one, "; 1 line holds \"v7(\" (7), with 2 lines around each:\n5\t" + lineOf(5) + "\n6\t")
                                   && has(one, "\n9\t" + lineOf(9) + "\n") && !has(one, "\n4\t") && !has(one, "\n10\t") ? 1 : 0, 1);
        P.eq("files.find_groups", has(four, "; 4 lines hold \"return x * 1\" (1, 10, 11, 12)") && has(four, "\n3\t" + lineOf(3) + "\n--\n8\t")
                                      && has(four, "\n12\t" + lineOf(12) + "\n") && !has(four, "\n4\t") ? 1 : 0, 1);
        const std::string none = toolText(call("read_file", input({ { "name", "notes.fm" }, { "find", "nothing like it" } })));
        P.eq("files.find_none", has(none, "; no line holds \"nothing like it\".") ? 1 : 0, 1);

        // SEARCH: find with regex (dsp/Regex.h), and find with no name, in every file (the tabs' order: each file's line
        // count, version and lines, two around each), a part read like any. The engine first: RE2's syntax (a table of
        // patterns and lines), its refusals in words, and its time linear in the text whatever the pattern.
        {
            struct Case
            {
                const char* pattern;
                const char* text;
                bool matches;
            };
            const Case cases[] = {
                { "abc", "xxabcxx", true },          { "abc", "xxabxcx", false },       { "^abc", "xabc", false },
                { "abc$", "xabc", true },            { "a.c", "a\xcf\x80" "c", true },  { "[^a-c]x", "ax", false },
                { "\\bgain\\b", "float gain;", true }, { "\\bgain\\b", "gains", false }, { "\\Bain", "gain", true },
                { "colou?r", "color", true },        { "^a{2,3}$", "aaaa", false },     { "^a{2,}$", "aaaaa", true },
                { "x{,3}", "x{,3}", true },          { "(?:foo|bar)baz", "xbazbaz", false }, { "(foo|bar)baz", "barbaz", true },
                { "(?i)GAIN", "gain", true },        { "GAIN", "gain", false },         { "(?i:G)AIN", "gain", false },
                { "[[:digit:]]+\\.\\d+f", "1.5f", true }, { "\\w+\\s*\\(", "foo (", true }, { "\\Qa.b(\\E", "axb(", false },
                { "\\Qa.b(\\E", "a.b(", true },      { "\\x{3c0}", "\xcf\x80", true },  { "(?P<n>ab)c", "abc", true },
                { "[]a]", "]", true },               { "[^\\d]", "5", false },          { "(?i)[^a]", "A", false },
                { "^$", "", true },                  { "a|", "zzz", true },             { "(a*)*b", "aaab", true },
                { "^\\Qab\\E*$", "a", true },        { "^\\Qab\\E*$", "abb", true },     { "^\\Qab\\E*$", "abab", false },
                { "^\\Qa|b)\\E$", "a|b)", true },    { "^(a){0}b$", "b", true },        { "^(?:a{0}|b){3}$", "bb", true },
            };
            std::string wrong;
            for (const Case& c : cases)
            {
                pg::regex::Regex re = pg::regex::Regex::compile(c.pattern);
                std::uint64_t steps = 100000;
                if (!re.ok() || (re.search(c.text, steps) == pg::regex::Found::yes) != c.matches)
                    wrong += std::string(" ") + c.pattern + (re.ok() ? "" : " (" + re.error() + ")");
            }
            std::printf("regex: %zu cases, wrong:%s\n", std::size(cases), wrong.empty() ? " none" : wrong.c_str());
            P.eq("files.regex_syntax", wrong.empty() ? 1 : 0, 1);
            const auto refused = [](const char* pattern) { return pg::regex::Regex::compile(pattern).error(); };
            P.eq("files.regex_refusals", has(refused("(a)\\1"), "backreferences are not supported") && has(refused("(?=a)"), "lookahead and lookbehind")
                                             && has(refused("a**"), "bad repetition operator: **") && has(refused("a{1001}"), "at most 1000")
                                             && has(refused("(a{100}){100}"), "too large") && has(refused("\\p{L}"), "\\p")
                                             && has(refused("(?:(?:()()()()()()()()()()a){1000}){5}"), "too large")
                                             && has(refused("(?:(?:()()()()a){1000}){4}"), "take too many steps to write out")
                                             && has(refused("\\Q\\E*"), "missing argument to repetition operator: *")
                                             && refused("[z-a]") == "invalid character class range: z-a (at character 2)" ? 1 : 0, 1);
            // (a+)+$ and (a|aa)+$ on 100,000 a's and a b: exponential for a backtracking engine, here a few steps a
            // character; a pattern whose states are many stops at its steps.
            const std::string aaa = std::string(100000, 'a') + "b";
            bool linear = true;
            for (const char* pattern : { "(a+)+$", "(a|aa)+$", "(a*)*c" })
            {
                pg::regex::Regex re = pg::regex::Regex::compile(pattern);
                const std::uint64_t budget = 20000000;
                std::uint64_t steps = budget;
                const auto t0 = std::chrono::steady_clock::now();
                const pg::regex::Found f = re.search(aaa, steps);
                const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
                std::printf("regex %s on %zu characters: %s, %llu steps, %.1f ms\n", pattern, aaa.size(), f == pg::regex::Found::no ? "no" : "?",
                            static_cast<unsigned long long>(budget - steps), ms);
                linear = linear && f == pg::regex::Found::no && budget - steps <= (aaa.size() + 1) * (2 * re.size() + 1) && ms < 1000.0;
            }
            pg::regex::Regex many = pg::regex::Regex::compile("a{0,1000}b");
            std::uint64_t few = 1000000;
            P.eq("files.regex_linear", linear && many.search(aaa, few) == pg::regex::Found::spent && few == 0 ? 1 : 0, 1);
            // Counts nested over what writes nothing (a{0}, (), \Q\E) write nothing, at once: written out, they would be
            // 1000^4 copies of nothing (a link's single worker held for hours).
            {
                const auto t0 = std::chrono::steady_clock::now();
                const auto msSince = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
                bool empty = true;
                for (const char* pattern : { "(((a{0}){1000}){1000}){1000}", "((((a{0}){1000}){1000}){1000}){1000}",
                                             "((((){0,1000}){0,1000}){0,1000}){0,1000}", "((((\\Q\\E){2,}){1000}){1000}){1000}x" })
                {
                    const pg::regex::Regex re = pg::regex::Regex::compile(pattern);
                    empty = empty && re.ok() && re.size() <= 2;
                    if (msSince() > 100.0)
                        break;                                  // too slow already (seconds, or hours, the next)
                }
                const double ms = msSince();
                std::printf("regex: nested counts of nothing compiled in %.3f ms\n", ms);
                P.eq("files.regex_compile_bounded", empty && ms < 100.0 ? 1 : 0, 1);
            }
        }
        {
            const std::string otherVersion = versionIn(toolText(call("read_file", input({ { "name", "other.fm" }, { "from", 1 } }))));
            const std::string otherLines = "1\t// other.fm\n2\tfloat other(float x) { return x; }\n";
            // A pattern in every file: the count in each, then each file's lines.
            const std::string pattern = "\\bv(7|11)\\(|other\\(";
            const std::string every = toolText(call("read_file", input({ { "find", juce::String(pattern) }, { "regex", true } })));
            std::printf("find %s, regex, every file:\n%s", pattern.c_str(), every.c_str());
            std::string around;
            for (int n = 5; n <= 12; ++n)
                around += std::to_string(n) + "\t" + lineOf(n) + "\n";
            P.eq("files.find_every_file", every == "3 lines match \"" + pattern + "\" (notes.fm 2, other.fm 1; none in the other file), with 2 lines "
                                                   "around each:\nnotes.fm: 12 lines, version " + version + "; lines 7, 11:\n" + around
                                                   + "other.fm: 2 lines, version " + otherVersion + "; line 2:\n" + otherLines ? 1 : 0, 1);
            // A text in every file, in another case when none holds it in its own; none anywhere.
            const std::string cased = toolText(call("read_file", input({ { "name", "" }, { "find", "OTHER(" } })));
            P.eq("files.find_every_case", cased == "1 line holds \"OTHER(\" (in another case) (other.fm 1; none in the other 2 files), with 2 lines around "
                                                   "each:\nother.fm: 2 lines, version " + otherVersion + "; line 2:\n" + otherLines ? 1 : 0, 1);
            const std::string casedPattern = toolText(call("read_file", input({ { "find", "OTHER\\(" }, { "regex", true } })));
            P.eq("files.find_every_case_regex", casedPattern == "1 line matches \"OTHER\\(\" (in another case) (other.fm 1; none in the other 2 files), with "
                                                               "2 lines around each:\nother.fm: 2 lines, version " + otherVersion + "; line 2:\n" + otherLines ? 1 : 0, 1);
            const std::string nowhere = toolText(call("read_file", input({ { "find", "nothing like it" } })));
            P.eq("files.find_every_none", nowhere == "No line of the 3 files holds \"nothing like it\".\n" ? 1 : 0, 1);
            // A pattern in one file, as a text's find.
            const std::string tens = toolText(call("read_file", input({ { "name", "notes.fm" }, { "find", "x \\* 1[0-2]\\.0f" }, { "regex", true } })));
            P.eq("files.find_regex", has(tens, "notes.fm: 12 lines, version " + version + "; 3 lines match \"x \\* 1[0-2]\\.0f\" (10, 11, 12), with 2 lines around each:\n8\t" + lineOf(8) + "\n")
                                         && has(tens, "\n12\t" + lineOf(12) + "\n") && !has(tens, "\n7\t") ? 1 : 0, 1);
            // Refused: a pattern it does not take (in words, and how to find the text itself); from or lines with no
            // name; no name and no find.
            const pg::ChatAgent::McpResult open = call("read_file", input({ { "find", "(v7" }, { "regex", true } }));
            const pg::ChatAgent::McpResult behind = call("read_file", input({ { "name", "notes.fm" }, { "find", "(?<=x)y" }, { "regex", true } }));
            const pg::ChatAgent::McpResult ranged = call("read_file", input({ { "find", "v7" }, { "from", 3 } }));
            const pg::ChatAgent::McpResult nameless = call("read_file", input({ { "lines", 3 } }));
            P.eq("files.find_refused", open.isError && toolText(open) == "find \"(v7\" is not a regex this search takes: missing ): the ( at character 1 is not "
                                                                         "closed. (Without regex, find looks for its text as it is.)"
                                           && behind.isError && has(toolText(behind), "lookahead and lookbehind")
                                           && ranged.isError && toolText(ranged) == "from and lines read one file: give its name too"
                                           && nameless.isError && has(toolText(nameless), "read_file needs a name (or find alone") ? 1 : 0, 1);

            // GREP: find's context (0 and 10), count (each file's, no lines) and skip (past the first 40, the last line
            // saying what is left and the skip that reads on), in one file and across the files.
            const std::string alone = toolText(call("read_file", input({ { "name", "notes.fm" }, { "find", "v7(" }, { "context", 0 } })));
            P.eq("grep.context_0", alone == "notes.fm: 12 lines, version " + version + "; 1 line holds \"v7(\" (7), the lines alone:\n7\t" + lineOf(7) + "\n" ? 1 : 0, 1);
            const std::string wide = toolText(call("read_file", input({ { "name", "notes.fm" }, { "find", "v7(" }, { "context", 10 } })));
            P.eq("grep.context_10", has(wide, "(7), with 10 lines around each:\n1\t" + lineOf(1) + "\n") && has(wide, "\n12\t" + lineOf(12) + "\n") ? 1 : 0, 1);
            const pg::ChatAgent::McpResult tooWide = call("read_file", input({ { "name", "notes.fm" }, { "find", "v7(" }, { "context", 11 } }));
            const pg::ChatAgent::McpResult unfound = call("read_file", input({ { "name", "notes.fm" }, { "context", 1 } }));
            const pg::ChatAgent::McpResult badSkip = call("read_file", input({ { "name", "notes.fm" }, { "find", "v7(" }, { "skip", -1 } }));
            P.eq("grep.refused", tooWide.isError && toolText(tooWide) == "context is how many lines around each, 0 to 10" && unfound.isError
                                     && toolText(unfound) == "context, count and skip go with find" && badSkip.isError
                                     && has(toolText(badSkip), "skip is how many") ? 1 : 0, 1);
            const std::string counted = toolText(call("read_file", input({ { "name", "notes.fm" }, { "find", "return x * 1" }, { "count", true } })));
            P.eq("grep.count_one", counted == "notes.fm: 12 lines, version " + version + "; 4 lines hold \"return x * 1\".\n" ? 1 : 0, 1);
            const std::string everyCount = toolText(call("read_file", input({ { "find", "\\bv[0-9]+\\(|other\\(" }, { "regex", true }, { "count", true } })));
            std::printf("count in every file:\n%s", everyCount.c_str());
            P.eq("grep.count_every", everyCount == "13 lines match \"\\bv[0-9]+\\(|other\\(\" (notes.fm 12, other.fm 1; none in the other file).\n" ? 1 : 0, 1);

            // skip: a file of 45 lines found, beside notes.fm.
            std::string many;
            for (int i = 1; i <= 45; ++i)
                many += "int k" + std::to_string(i) + " = " + std::to_string(i) + ";\n";
            pg::Draft md = fd;
            md.files.push_back({ "many.fm", many });
            processor.editorPort().setDraft(md);
            const std::string first40 = toolText(call("read_file", input({ { "name", "many.fm" }, { "find", "int k" }, { "context", 0 } })));
            const std::string rest = toolText(call("read_file", input({ { "name", "many.fm" }, { "find", "int k" }, { "context", 0 }, { "skip", 40 } })));
            const std::string pastAll = toolText(call("read_file", input({ { "name", "many.fm" }, { "find", "int k" }, { "skip", 45 } })));
            std::printf("skip, the first 40's end and the rest:\n%s%s%s", first40.substr(first40.size() > 120 ? first40.size() - 120 : 0).c_str(),
                        rest.c_str(), pastAll.c_str());
            const auto endsWith = [](const std::string& t, const std::string& e) { return t.size() >= e.size() && t.compare(t.size() - e.size(), e.size(), e) == 0; };
            P.eq("grep.skip_last_line", endsWith(first40, "\n40\tint k40 = 40;\n(5 more: call again with skip=40, or give find a longer text)\n")
                                            && !has(first40, "\n41\t") ? 1 : 0, 1);
            P.eq("grep.skip_reads_on", has(rest, "; 45 lines hold \"int k\" (41, 42, 43, 44, 45), the lines alone, after the first 40:\n41\tint k41 = 41;\n")
                                           && endsWith(rest, "\n45\tint k45 = 45;\n") && !has(rest, "more:") ? 1 : 0, 1);
            P.eq("grep.skip_past_all", has(pastAll, "; 45 lines hold \"int k\": skip=45 passes over all of them.\n") ? 1 : 0, 1);
            // Across the files: the lines found counted in the tabs' order, skip passing over notes.fm's 12 and 38 of
            // many.fm's.
            const std::string across = toolText(call("read_file", input({ { "find", "int k|\\bv[0-9]+\\(" }, { "regex", true }, { "context", 0 } })));
            const std::string acrossOn = toolText(call("read_file", input({ { "find", "int k|\\bv[0-9]+\\(" }, { "regex", true }, { "context", 0 },
                                                                            { "skip", 50 } })));
            std::printf("across the files, skip 50:\n%s", acrossOn.c_str());
            P.eq("grep.skip_across", endsWith(across, "\n28\tint k28 = 28;\n(17 more: call again with skip=40, or give find a narrower pattern, or a file's name)\n")
                                         && has(acrossOn, "57 lines match \"int k|\\bv[0-9]+\\(\" (notes.fm 12, many.fm 45; none in the other 2 files), the lines "
                                                          "alone, after the first 50:\nmany.fm: 45 lines, version ")
                                         && has(acrossOn, "; lines 39, 40, 41, 42, 43, 44, 45:\n39\tint k39 = 39;\n") && !has(acrossOn, "notes.fm:")
                                         && endsWith(acrossOn, "\n45\tint k45 = 45;\n") ? 1 : 0, 1);
            // Long lines: a line found that its own context crowds out, or whose lines after it do, is passed or shown by
            // what the last line says to call next, in one file and across the files: never the same call again.
            std::string crowded, spread;
            for (int i = 1; i <= 10; ++i)
                crowded += "// " + std::string(697, 'a') + "\n";
            crowded += "// needle " + std::string(5990, 'b') + "\n// end\n";
            for (int i = 1; i <= 80; ++i)
                spread += (i == 21 || i == 61 ? "// needle " : "// thread ") + std::string(590, 'c') + "\n";
            const auto callsUntil = [&](const char* name, const char* line) {
                int skip = 0, context = 10;
                for (int calls = 1; calls <= 6; ++calls)
                {
                    juce::var in = input({ { "find", "needle" }, { "context", context }, { "skip", skip } });
                    if (name != nullptr)
                        in.getDynamicObject()->setProperty("name", name);
                    const std::string t = toolText(call("read_file", in));
                    if (has(t, line))
                        return calls;
                    const std::size_t at = t.rfind("(cut here"), s = t.find("skip=", at == std::string::npos ? t.size() : at);
                    if (s == std::string::npos)
                        return 0;
                    skip = std::atoi(t.c_str() + s + 5);
                    if (const std::size_t c = t.find("context=", s); c != std::string::npos)
                        context = std::atoi(t.c_str() + c + 8);
                }
                return 0;
            };
            int crowdedCalls[2], spreadCalls[2];
            for (const bool named : { true, false })
            {
                md.files.back() = { "wide.fm", crowded };
                processor.editorPort().setDraft(md);
                crowdedCalls[named ? 0 : 1] = callsUntil(named ? "wide.fm" : nullptr, "\n11\t// needle b");
                md.files.back() = { "wide.fm", spread };
                processor.editorPort().setDraft(md);
                spreadCalls[named ? 0 : 1] = callsUntil(named ? "wide.fm" : nullptr, "\n61\t// needle c");
            }
            std::printf("a line crowded out shows after %d and %d calls, the second of two far apart after %d and %d\n", crowdedCalls[0],
                        crowdedCalls[1], spreadCalls[0], spreadCalls[1]);
            P.eq("grep.crowded_out_shows", crowdedCalls[0] > 1 && crowdedCalls[1] > 1 ? 1 : 0, 1);
            P.eq("grep.crowded_after_goes_on", spreadCalls[0] > 1 && spreadCalls[1] > 1 ? 1 : 0, 1);
            processor.editorPort().setDraft(fd);
            for (int k = 0; k < 40 && panel.editor().text() != fileText("notes.fm"); ++k)
                host.tick(1);
        }

        // A part read is not the file seen: the user edits both files while the chat's Claude listens; it then reads a
        // part of notes.fm and other.fm whole, and edits notes.fm. The next state sends notes.fm again (the user's line
        // and the edit in it: an edit of a text it had not seen whole marks nothing seen) and names other.fm unchanged.
        {
            script->add(fake::Response::ok(fake::Sse().start().text("A look first.").end()));
            agent.send("look at the files");
            agent.waitIdle();
            script->add(fake::Response::ok(fake::Sse().start().tool("toolu_f1", "listen", input({ { "seconds", 1.0 } })).end("tool_use")));
            script->add(fake::Response::ok(fake::Sse()
                                               .start()
                                               .tool("toolu_f2", "read_file", input({ { "name", "notes.fm" }, { "from", 1 }, { "lines", 2 } }))
                                               .tool("toolu_f3", "read_file", input({ { "name", "other.fm" } }))
                                               .tool("toolu_f4", "edit_file", input({ { "name", "notes.fm" }, { "old_text", "return x * 2.0f;" },
                                                                                      { "new_text", "return x * 2.5f;" } }))
                                               .end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("Read.").end()));
            agent.send("read the top of notes.fm");
            for (int k = 0; k < 2000 && agent.chatState().activity != "Listening"; ++k)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            pg::Draft typed = processor.editorPort().draft();
            for (pg::SourceFile& f : typed.files)
                if (f.name == "notes.fm" || f.name == "other.fm")
                    f.text += "// typed while it listened\n";
            processor.editorPort().setDraft(typed);
            agent.waitIdle();
            processor.getParameters()[0]->setValueNotifyingHost(0.4f);     // a state goes with the next message
            script->add(fake::Response::ok(fake::Sse().start().text("Seen.").end()));
            agent.send("and now?");
            agent.waitIdle();
            std::string state;
            for (const auto& b : arr(messagesOf(script->body(script->postCount() - 1)).getLast().getProperty("content", {})))
                if (str(b, "text").rfind("<plugin_state>", 0) == 0)
                    state = str(b, "text");
            P.eq("files.part_read_unseen", has(state, "<file name=\"notes.fm\">\n") && has(state, "<file name=\"other.fm\" lines=\"3\" unchanged=\"true\"/>") ? 1 : 0, 1);
            P.eq("files.part_read_edit_unseen", has(state, "return x * 2.5f;") && has(state, "// typed while it listened\n") ? 1 : 0, 1);
            // An edit of a text it had seen is seen: the state after it names notes.fm unchanged.
            script->add(fake::Response::ok(fake::Sse()
                                               .start()
                                               .tool("toolu_f5", "edit_file", input({ { "name", "notes.fm" }, { "old_text", "// typed while it listened\n" },
                                                                                      { "new_text", "// edited once seen\n" } }))
                                               .end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("Edited.").end()));
            agent.send("reword the comment");
            agent.waitIdle();
            processor.getParameters()[0]->setValueNotifyingHost(0.45f);
            script->add(fake::Response::ok(fake::Sse().start().text("Seen.").end()));
            agent.send("and now?");
            agent.waitIdle();
            std::string after;
            for (const auto& b : arr(messagesOf(script->body(script->postCount() - 1)).getLast().getProperty("content", {})))
                if (str(b, "text").rfind("<plugin_state>", 0) == 0)
                    after = str(b, "text");
            P.eq("files.edit_of_seen_seen", has(fileText("notes.fm"), "// edited once seen\n")
                                                && has(after, "<file name=\"notes.fm\" lines=\"13\" unchanged=\"true\"/>") ? 1 : 0, 1);
            pg::Draft back = processor.editorPort().draft();
            for (pg::SourceFile& f : back.files)
                if (f.name == "notes.fm")
                    f.text = notes;
            processor.editorPort().setDraft(back);
            for (int k = 0; k < 40 && panel.editor().text() != notes; ++k)
                host.tick(1);
        }

        // edit_file: a passage that does not occur gets the closest one back, numbered, and what differs.
        const pg::ChatAgent::McpResult miss = call("edit_file", input({ { "name", "notes.fm" }, { "old_text", "float v5(float x) { return x * 5.5f; }" },
                                                                         { "new_text", "float v5(float x) { return x; }" } }));
        std::printf("edit_file, a miss:\n%s\n", toolText(miss).c_str());
        P.eq("files.miss_closest", miss.isError && has(toolText(miss), "old_text does not occur in notes.fm. The closest passage, line 5:\n5\t" + lineOf(5) + "\n")
                                       && has(toolText(miss), "What differs: line 5 is `" + lineOf(5) + "` where old_text has `float v5(float x) { return x * 5.5f; }` (`0` against `5`)")
                                       && has(toolText(miss), "Nothing was changed.") && fileText("notes.fm") == notes ? 1 : 0, 1);
        const pg::ChatAgent::McpResult spaces = call("edit_file", input({ { "name", "notes.fm" }, { "old_text", juce::String(lineOf(3) + "\n  " + lineOf(4)) },
                                                                           { "new_text", "x" } }));
        P.eq("files.miss_spaces", spaces.isError && has(toolText(spaces), "The closest passage, lines 3 to 4:\n3\t")
                                      && has(toolText(spaces), "line 4 differs only in its spaces or tabs") ? 1 : 0, 1);
        const pg::ChatAgent::McpResult many = call("edit_file", input({ { "name", "notes.fm" }, { "old_text", "return x * 1" }, { "new_text", "x" } }));
        P.eq("files.occurs_many", many.isError && has(toolText(many), "old_text occurs 4 times in notes.fm (lines 1, 10, 11 and 12)") ? 1 : 0, 1);
        // A fragment of a long line with a letter missing: that line is the closest (its other characters do not drown it).
        {
            const std::string longLine = "const float y = level * (0.6f * osc.process(phase, shape) + noiseAmount * noise.next())"
                                         " * env.value(attack, release);";
            pg::Draft ld = processor.editorPort().draft();
            ld.files.push_back({ "long.fm", "// long.fm\n" + longLine + "\n" });
            processor.editorPort().setDraft(ld);
            const pg::ChatAgent::McpResult frag = call("edit_file", input({ { "name", "long.fm" }, { "old_text", "noiseAmount * noise.nxt()" },
                                                                             { "new_text", "x" } }));
            std::printf("edit_file, a fragment of a long line:\n%s\n", toolText(frag).c_str());
            P.eq("files.miss_fragment", frag.isError && has(toolText(frag), "The closest passage, line 2:\n2\t" + longLine + "\n") ? 1 : 0, 1);
            ld.files.pop_back();
            processor.editorPort().setDraft(ld);
        }
        // A list with one bad edit changes nothing and names it.
        juce::Array<juce::var> bad;
        bad.add(input({ { "old_text", juce::String(lineOf(2)) }, { "new_text", "float v2(float x) { return -x; }" } }));
        bad.add(input({ { "old_text", "no such line" }, { "new_text", "x" } }));
        bad.add(input({ { "old_text", juce::String(lineOf(9)) }, { "new_text", "float v9(float x) { return -x; }" } }));
        const pg::ChatAgent::McpResult refused = call("edit_file", input({ { "name", "notes.fm" }, { "edits", juce::var(bad) } }));
        P.eq("files.list_one_bad", refused.isError && has(toolText(refused), "Edit 2 of 3: old_text does not occur in notes.fm (as the edits before it leave it)")
                                       && has(toolText(refused), "Nothing was changed.") && fileText("notes.fm") == notes && panel.editor().text() == notes ? 1 : 0, 1);
        // A good list: every edit, in one write the user undoes in one step.
        juce::Array<juce::var> good;
        good.add(bad[0]);
        // An error's lines are cut where a character starts: old_text's with an emoji across the cut, a diff's too. What
        // follows the cut is whole.
        {
            const std::string emoji = "\xf0\x9f\x8e\x9b";
            const auto padded = [&](std::size_t bytes) { return "float v4(float x) { // " + std::string(bytes - 23, 'e') + emoji + " knob, and more after it"; };
            pg::Draft ld = processor.editorPort().draft();
            ld.files.push_back({ "wide.fm", "float v4(float x) { // " + std::string(93, 'e') + "? knob, and more after it\n" });
            processor.editorPort().setDraft(ld);
            const pg::ChatAgent::McpResult cut = call("edit_file", input({ { "name", "wide.fm" }, { "new_text", "x" },
                                                                          { "old_text", juce::String::fromUTF8((padded(116) + "\n").c_str()) } }));
            const std::string text = toolText(cut);
            std::printf("edit_file, a long line that misses, an emoji at the cut:\n%s\n", text.c_str());
            P.eq("files.miss_cut_whole", cut.isError && has(text, "where old_text has `float v4(float x) { // " + std::string(93, 'e') + "...`")
                                             && has(text, "(`?` against `" + emoji + "`)") && has(text, "Nothing was changed.") ? 1 : 0, 1);
            const std::string diff = "--- a/notes.fm\n+++ b/notes.fm\n@@ -1 +1 @@\n-x\n" + padded(59) + "\n+y\n";
            const std::string quotedText = toolText(call("edit_file", input({ { "files", juce::String::fromUTF8(diff.c_str()) } })));
            P.eq("files.diff_quote_cut_whole", has(quotedText, std::string(36, 'e') + "...` is not a context, - or + line") && !has(quotedText, "\xf0")
                                                   && has(quotedText, "Nothing was changed.") ? 1 : 0, 1);
            ld.files.pop_back();
            processor.editorPort().setDraft(ld);
        }
        good.add(bad[2]);
        std::string want = notes;
        want.replace(want.find(lineOf(2)), lineOf(2).size(), "float v2(float x) { return -x; }");
        want.replace(want.find(lineOf(9)), lineOf(9).size(), "float v9(float x) { return -x; }");
        const pg::ChatAgent::McpResult edited = call("edit_file", input({ { "name", "notes.fm" }, { "edits", juce::var(good) } }));
        std::printf("edit_file, two edits: %s\n", toolText(edited).c_str());
        funkgui::TextEditor& ed = panel.editor();
        const bool merged = ed.text() == want && fileText("notes.fm") == want;
        const bool back = ed.undo() && ed.text() == notes;
        const bool again = ed.redo() && ed.text() == want;
        P.eq("files.list_applied", !edited.isError && has(toolText(edited), "Edited notes.fm: 2 edits, one step the user can undo; now 12 lines, version ") && merged ? 1 : 0, 1);
        P.eq("files.list_one_undo_step", back && again ? 1 : 0, 1);
        host.tick(2);
        // expected: written only while the file is the version read; the user's edit in between is kept, and shown.
        const std::string read = toolText(call("read_file", input({ { "name", "notes.fm" } })));
        const std::string v1 = versionIn(read);
        P.eq("files.read_whole", read == "notes.fm: 12 lines, version " + v1 + ".\n" + fileText("notes.fm") ? 1 : 0, 1);
        pg::Draft user = processor.editorPort().draft();
        for (pg::SourceFile& f : user.files)
            if (f.name == "notes.fm")
                f.text.insert(f.text.find("float v6"), "// the user's line\n");
        processor.editorPort().setDraft(user);
        const std::string theirs = fileText("notes.fm");
        juce::Array<juce::var> mine;
        mine.add(input({ { "old_text", "float v1(" }, { "new_text", "float w1(" } }));
        const pg::ChatAgent::McpResult guarded = call("edit_file", input({ { "name", "notes.fm" }, { "edits", juce::var(mine) }, { "expected", juce::String(v1) } }));
        std::printf("edit_file with expected, after the user's edit:\n%s\n", allText(guarded).c_str());
        // The result's first line names what the user changed since the last MCP call (the edit, by its file).
        P.eq("files.hint_names_the_edit", allText(guarded).rfind("(The user changed 1 thing since the last MCP call here: the user edited notes.fm. "
                                                                 "get_status with since shows it.)", 0) == 0 ? 1 : 0, 1);
        P.eq("files.expected_refuses", guarded.isError && has(toolText(guarded), "notes.fm changed since version " + v1 + " (the user's edit, which is kept): nothing was written.")
                                           && has(toolText(guarded), "\n+// the user's line\n") && fileText("notes.fm") == theirs ? 1 : 0, 1);
        const std::string refusal = toolText(guarded);
        const std::size_t nowAt = refusal.find("Its version now: ");
        const std::string v2 = nowAt == std::string::npos ? std::string() : refusal.substr(nowAt + 17, 8);
        const pg::ChatAgent::McpResult retried = call("edit_file", input({ { "name", "notes.fm" }, { "edits", juce::var(mine) }, { "expected", juce::String(v2) } }));
        P.eq("files.expected_then_writes", !retried.isError && has(fileText("notes.fm"), "float w1(") && has(fileText("notes.fm"), "// the user's line\n") ? 1 : 0, 1);
        // The version given the oldest of the 16 kept: comparing keeps nothing, so it is still there to show what changed.
        const std::string v3 = versionIn(toolText(call("read_file", input({ { "name", "notes.fm" } }))));
        for (int i = 0; i < 15; ++i)                          // fifteen newer versions, of another file
        {
            agent.mcpCall("write_file", input({ { "name", "other.fm" }, { "content", juce::String("// other, version " + std::to_string(i) + "\n") } }));
            processor.poll();
        }
        pg::Draft later = processor.editorPort().draft();
        for (pg::SourceFile& f : later.files)
            if (f.name == "notes.fm")
                f.text += "// the user's last line\n";
        processor.editorPort().setDraft(later);
        juce::Array<juce::var> renamed;
        renamed.add(input({ { "old_text", "float w1(" }, { "new_text", "float u1(" } }));
        const pg::ChatAgent::McpResult oldest = call("edit_file", input({ { "name", "notes.fm" }, { "edits", juce::var(renamed) }, { "expected", juce::String(v3) } }));
        std::printf("edit_file with the oldest version kept:\n%s\n", toolText(oldest).c_str());
        P.eq("files.expected_oldest_kept", oldest.isError && has(toolText(oldest), "Its lines changed since (+1 -0):\n")
                                               && has(toolText(oldest), "\n+// the user's last line\n") && !has(fileText("notes.fm"), "float u1(") ? 1 : 0, 1);
        // edit_circuit's result gives the version it wrote; an `expected` from before it is refused as Claude's own
        // change, never the user's.
        {
            pg::Draft cd = processor.editorPort().draft();
            cd.files.push_back({ "tone.cir", cir::written(pg::findLibraryFile("diodetone.cir")->source) });
            processor.editorPort().setDraft(cd);
            const std::string before = versionIn(toolText(call("read_file", input({ { "name", "tone.cir" } }))));
            juce::Array<juce::var> ops;
            ops.add("set R2 680");
            const pg::ChatAgent::McpResult drew = call("edit_circuit", input({ { "name", "tone.cir" }, { "ops", juce::var(ops) } }));
            const std::string drawn = versionIn(toolText(drew));
            juce::Array<juce::var> retune;
            retune.add(input({ { "old_text", "C2     b  0  22n" }, { "new_text", "C2     b  0  33n" } }));
            const pg::ChatAgent::McpResult stale = call("edit_file", input({ { "name", "tone.cir" }, { "edits", juce::var(retune) },
                                                                             { "expected", juce::String(before) } }));
            std::printf("edit_file with the version from before edit_circuit:\n%s\n", toolText(stale).c_str());
            P.eq("files.circuit_version", !drew.isError && drawn.size() == 8 && drawn != before ? 1 : 0, 1);
            P.eq("files.expected_after_circuit", stale.isError
                                                     && has(toolText(stale), "tone.cir changed since version " + before + " (now version " + drawn
                                                                                 + ", which one of your own calls gave): nothing was written.")
                                                     && !has(toolText(stale), "the user's edit") && has(fileText("tone.cir"), "22n") ? 1 : 0, 1);
        }
        // Two Claudes: the plugin's chat reads a version, Claude Desktop writes the next; the chat's stale `expected` is
        // refused naming Claude Desktop's call, never "one of your own".
        {
            const auto chatTool = [&](const char* id, const char* tool, const juce::var& in) {
                const int before = script->postCount();
                script->add(fake::Response::ok(fake::Sse().start().tool(id, tool, in).end("tool_use")));
                script->add(fake::Response::ok(fake::Sse().start().text("Done.").end()));
                agent.send("go on");
                agent.waitIdle();
                processor.poll();
                std::string out;
                if (script->postCount() >= before + 2)
                {
                    const juce::Array<juce::var> m = messagesOf(script->body(before + 1));
                    const juce::var last = m.isEmpty() ? juce::var() : m[m.size() - 1];
                    for (const juce::var& b : arr(last.getProperty("content", {})))
                        if (str(b, "type") == "tool_result")
                        {
                            const juce::var c = b.getProperty("content", {});
                            if (c.isString())
                                out += c.toString().toStdString();
                            for (const juce::var& t : arr(c))
                                out += str(t, "text");
                        }
                }
                return out;
            };
            const std::string chatRead = chatTool("toolu_v1", "read_file", input({ { "name", "notes.fm" } }));
            const std::string vChat = versionIn(chatRead);
            const pg::ChatAgent::McpResult desk = call("write_file", input({ { "name", "notes.fm" },
                                                                             { "content", juce::String(fileText("notes.fm") + "// Claude Desktop's line\n") } }));
            const std::string vDesk = versionIn(toolText(desk));
            juce::Array<juce::var> e1;
            e1.add(input({ { "old_text", "// Claude Desktop's line" }, { "new_text", "// the chat's line" } }));
            const std::string stale = chatTool("toolu_v2", "edit_file", input({ { "name", "notes.fm" }, { "edits", juce::var(e1) },
                                                                                 { "expected", juce::String(vChat) } }));
            std::printf("the chat's edit_file after Claude Desktop's write:\n%s\n", stale.c_str());
            P.eq("files.expected_other_claude", !vChat.empty() && !vDesk.empty() && vChat != vDesk
                                                    && has(stale, "notes.fm changed since version " + vChat + " (now version " + vDesk
                                                                      + ", which a call of Claude Desktop's gave): nothing was written.")
                                                    && has(fileText("notes.fm"), "// Claude Desktop's line") ? 1 : 0, 1);
        }
        // MULTI: edit_file's files, several files' edits in one write (all or none, each file's version guard), which the
        // editor merges as one undo step across their tabs; and as a unified diff.
        {
            const auto settle = [&] {
                processor.poll();
                for (int k = 0; k < 40; ++k)
                {
                    host.tick(1);
                    const int a = panel.activeFile();
                    if (a >= 0 && panel.editor().text() == fileText(panel.fileName(a)))
                        break;
                }
            };
            const auto write = [&](const char* name, const std::string& text) {
                agent.mcpCall("write_file", input({ { "name", name }, { "content", juce::String(text) } }));
                settle();
            };
            const auto edit = [&](const juce::var& in) {
                const pg::ChatAgent::McpResult r = agent.mcpCall("edit_file", in);
                settle();
                return r;
            };
            const auto tabOf = [&](const std::string& name) {
                for (int i = 0; i < panel.fileCount(); ++i)
                    if (panel.fileName(i) == name)
                        return i;
                return -1;
            };
            // A key in the text of a tab (shown first by a click on it), then a frame: the Panel gives its files to the
            // processor.
            const auto keysIn = [&](const std::string& name, const char* spec) {
                const funkgui::Point t = panel.centreOfTab(tabOf(name));
                host.click(t.x, t.y);
                host.tick(1);
                const funkgui::Rect eb = panel.editor().bounds();
                host.click(eb.centreX(), eb.centreY());
                host.keys(spec);
                host.tick(2);
            };
            const auto files = [](std::initializer_list<juce::var> entries) {
                juce::Array<juce::var> a;
                for (const juce::var& e : entries)
                    a.add(e);
                return juce::var(a);
            };
            write("notes.fm", notes);
            write("other.fm", other);
            juce::Array<juce::var> two;
            two.add(input({ { "old_text", juce::String(lineOf(2)) }, { "new_text", "float v2(float x) { return -x; }" } }));
            two.add(input({ { "old_text", juce::String(lineOf(9)) }, { "new_text", "float v9(float x) { return -x; }" } }));
            std::string notesEdited = notes;
            notesEdited.replace(notesEdited.find(lineOf(2)), lineOf(2).size(), "float v2(float x) { return -x; }");
            notesEdited.replace(notesEdited.find(lineOf(9)), lineOf(9).size(), "float v9(float x) { return -x; }");
            std::string otherEdited = other;
            otherEdited.replace(otherEdited.find("return x;"), 9, "return -x;");
            const juce::var both = files({ input({ { "name", "notes.fm" }, { "edits", juce::var(two) } }),
                                           input({ { "name", "other.fm" }, { "old_text", "return x;" }, { "new_text", "return -x;" } }) });

            // A bad edit in the second file: nothing changes in either.
            const pg::ChatAgent::McpResult oneBad = edit(input({ { "files", files({ input({ { "name", "notes.fm" }, { "edits", juce::var(two) } }),
                                                                                 input({ { "name", "other.fm" }, { "old_text", "no such line" },
                                                                                         { "new_text", "x" } }) }) } }));
            std::printf("edit_file files, one bad:\n%s\n", toolText(oneBad).c_str());
            P.eq("multi.one_bad_none", oneBad.isError && has(toolText(oneBad), "other.fm: old_text does not occur in other.fm.")
                                           && has(toolText(oneBad), "Nothing was changed.") && fileText("notes.fm") == notes
                                           && fileText("other.fm") == other ? 1 : 0, 1);
            // files with name: refused.
            const pg::ChatAgent::McpResult mixed = edit(input({ { "name", "notes.fm" }, { "files", both } }));
            P.eq("multi.mixed_refused", mixed.isError && has(toolText(mixed), "Give files, or name and its edits, not both") ? 1 : 0, 1);

            // Both files in one write: the result names each, the editor's tabs have both, the chat's card one row.
            const pg::ChatAgent::McpResult applied = edit(input({ { "files", both } }));
            std::printf("edit_file files:\n%s\n", toolText(applied).c_str());
            P.eq("multi.applied", !applied.isError
                                      && toolText(applied).rfind("Edited 2 files, one step the user can undo:\n- notes.fm: 2 edits; now 12 lines, version ", 0) == 0
                                      && has(toolText(applied), "\n- other.fm: 1 edit; now 2 lines, version ") && fileText("notes.fm") == notesEdited
                                      && fileText("other.fm") == otherEdited && panel.fileName(panel.activeFile()) == "notes.fm"
                                      && panel.editor().text() == notesEdited ? 1 : 0, 1);
            P.eq("multi.entry", lastText(agent.chatState(), pg::ChatEntry::Kind::tool) == "edited notes.fm and other.fm (3 changes)" ? 1 : 0, 1);
            // Cmd-Z in either tab undoes both (the processor then has both as they were); Cmd-Shift-Z redoes both.
            keysIn("other.fm", "cmd+z");
            const bool undone = fileText("notes.fm") == notes && fileText("other.fm") == other;
            keysIn("notes.fm", "cmd+shift+z");
            const bool redone = fileText("notes.fm") == notesEdited && fileText("other.fm") == otherEdited;
            P.eq("multi.one_undo_step", undone && redone ? 1 : 0, 1);
            // Typed in since: Cmd-Z in notes.fm undoes notes.fm's part alone, and other.fm keeps the typing and the edit.
            keysIn("other.fm", "q");
            const std::string typed = fileText("other.fm");
            keysIn("notes.fm", "cmd+z");
            P.eq("multi.undo_keeps_typing", typed != otherEdited && fileText("other.fm") == typed && fileText("notes.fm") == notes ? 1 : 0, 1);

            // The user types between the read and the write (planted): nothing is overwritten; the edits run again on
            // the new text and both files are written. With other.fm's version given, nothing is written to either.
            write("notes.fm", notes);
            write("other.fm", other);
            const auto plant = [&](int attempt) {
                if (attempt > 0)
                    return;
                pg::Draft d = processor.editorPort().draft();
                for (pg::SourceFile& f : d.files)
                    if (f.name == "other.fm")
                        f.text += "// typed meanwhile\n";
                processor.editorPort().setDraft(d);
            };
            agent.setFileWriteHookForTests(plant);
            const pg::ChatAgent::McpResult plantedWrite = edit(input({ { "files", both } }));
            P.eq("multi.typing_kept", !plantedWrite.isError && fileText("notes.fm") == notesEdited && fileText("other.fm") == otherEdited + "// typed meanwhile\n" ? 1 : 0, 1);
            write("notes.fm", notes);
            write("other.fm", other);
            const std::string otherVersion = versionIn(toolText(agent.mcpCall("read_file", input({ { "name", "other.fm" } }))));
            const pg::ChatAgent::McpResult guardedBoth = edit(input({ { "files", files({ input({ { "name", "notes.fm" }, { "edits", juce::var(two) } }),
                                                                                     input({ { "name", "other.fm" }, { "old_text", "return x;" },
                                                                                             { "new_text", "return -x;" },
                                                                                             { "expected", juce::String(otherVersion) } }) }) } }));
            agent.setFileWriteHookForTests(nullptr);
            std::printf("edit_file files, other.fm typed in with its version given:\n%s\n", toolText(guardedBoth).c_str());
            P.eq("multi.expected_none", guardedBoth.isError
                                            && has(toolText(guardedBoth), "other.fm changed since version " + otherVersion
                                                                          + " (the user's edit, which is kept): nothing was written to any file.")
                                            && fileText("notes.fm") == notes && fileText("other.fm") == other + "// typed meanwhile\n" ? 1 : 0, 1);

            // The user's undo of Claude's edit, back to a text Claude read before it: an `expected` of the edit's version is
            // refused as the user's change, never as one of Claude's own calls (the text now is one a read gave, but
            // before that version); a second refusal the same, though the first showed it.
            write("other.fm", other);
            const std::string readFirst = versionIn(toolText(agent.mcpCall("read_file", input({ { "name", "other.fm" } }))));
            const std::string own = versionIn(toolText(edit(input({ { "name", "other.fm" }, { "old_text", "return x;" }, { "new_text", "return -x;" } }))));
            keysIn("other.fm", "cmd+z");
            const bool undoneByUser = fileText("other.fm") == other;
            const auto afterUndo = [&] {
                return toolText(edit(input({ { "name", "other.fm" }, { "old_text", "return -x;" }, { "new_text", "return 2.0f * x;" },
                                             { "expected", juce::String(own) } })));
            };
            const std::string firstRefusal = afterUndo(), secondRefusal = afterUndo();
            std::printf("edit_file with the edit's version, after the user's undo:\n%s\n", firstRefusal.c_str());
            const auto namesTheUser = [&](const std::string& said) {
                return has(said, "other.fm changed since version " + own + " (the user's edit, which is kept): nothing was written.")
                    && has(said, "Its version now: " + readFirst + ".") && !has(said, "your own calls");
            };
            P.eq("files.undo_names_the_user", undoneByUser && own.size() == 8 && own != readFirst && namesTheUser(firstRefusal)
                                                  && fileText("other.fm") == other ? 1 : 0, 1);
            P.eq("files.undo_again_the_user", namesTheUser(secondRefusal) ? 1 : 0, 1);

            // A unified diff of two files: git's headers, a hunk whose context occurs twice (the one nearest its line),
            // a blank context line whose space was lost, a file's last line without a line end; one undo step.
            write("notes.fm", notes);
            write("other.fm", other);
            write("twice.fm", "// twice\nx = 1;\ny = 2;\n\nx = 1;\ny = 2;");
            const std::string diff = "diff --git a/notes.fm b/notes.fm\nindex 1a2b3c4..5d6e7f8 100644\n--- a/notes.fm\n+++ b/notes.fm\n"
                                     "@@ -10,3 +10,3 @@ float v9(float x)\n " + lineOf(10) + "\n-" + lineOf(11) + "\n+float v11(float x) { return x * 11.5f; }\n "
                                   + lineOf(12) + "\n"
                                     "--- a/twice.fm\n+++ b/twice.fm\n@@ -6,2 +6,2 @@\n x = 1;\n-y = 2;\n\\ No newline at end of file\n+y = 3;\n"
                                     "\\ No newline at end of file\n@@ -3,3 +3,3 @@\n y = 2;\n\n-x = 1;\n+x = 0;\n";
            const pg::ChatAgent::McpResult patched = edit(input({ { "files", juce::String(diff) } }));
            std::printf("edit_file files, a diff:\n%s\n", toolText(patched).c_str());
            std::string notesPatched = notes;
            notesPatched.replace(notesPatched.find(lineOf(11)), lineOf(11).size(), "float v11(float x) { return x * 11.5f; }");
            P.eq("multi.diff_applied", !patched.isError && has(toolText(patched), "- notes.fm: 1 hunk; now 12 lines")
                                           && has(toolText(patched), "- twice.fm: 2 hunks; now 6 lines") && fileText("notes.fm") == notesPatched
                                           && fileText("twice.fm") == "// twice\nx = 1;\ny = 2;\n\nx = 0;\ny = 3;" ? 1 : 0, 1);
            keysIn("twice.fm", "cmd+z");
            P.eq("multi.diff_one_undo_step", fileText("notes.fm") == notes && fileText("twice.fm") == "// twice\nx = 1;\ny = 2;\n\nx = 1;\ny = 2;" ? 1 : 0, 1);
            // A hunk whose lines do not occur: the closest passage, and nothing changed in any file.
            const std::string missDiff = "--- a/notes.fm\n+++ b/notes.fm\n@@ -5,2 +5,2 @@\n " + lineOf(5) + "\n-float v6(float x) { return x * 6.5f; }\n+x\n"
                                     "--- a/twice.fm\n+++ b/twice.fm\n@@ -1 +1 @@\n-// twice\n+// two\n";
            const pg::ChatAgent::McpResult missed = edit(input({ { "files", juce::String(missDiff) } }));
            std::printf("edit_file files, a diff that misses:\n%s\n", toolText(missed).c_str());
            P.eq("multi.diff_miss", missed.isError && has(toolText(missed), "notes.fm (@@ -5): its old lines (context and -) do not occur in notes.fm.")
                                        && has(toolText(missed), "The closest passage, lines 5 to 6:\n5\t") && fileText("notes.fm") == notes
                                        && has(fileText("twice.fm"), "// twice\n") ? 1 : 0, 1);
            const pg::ChatAgent::McpResult made = edit(input({ { "files", "--- /dev/null\n+++ b/new.fm\n@@ -0,0 +1 @@\n+float n;\n" } }));
            P.eq("multi.diff_new_file_refused", made.isError && has(toolText(made), "The diff makes a new file, new.fm: write_file does that. Nothing was changed.") ? 1 : 0, 1);
            // Hunks of new lines alone (diff -U0's): at the start, and after a last line with no line end.
            const pg::ChatAgent::McpResult added = edit(input({ { "files", "--- twice.fm\n+++ twice.fm\n@@ -0,0 +1 @@\n+// top\n@@ -6,0 +8 @@\n+z = 3;\n" } }));
            P.eq("multi.diff_inserts", !added.isError && fileText("twice.fm") == "// top\n// twice\nx = 1;\ny = 2;\n\nx = 1;\ny = 2;\nz = 3;\n" ? 1 : 0, 1);
            // New lines whose only context is a blank line after them (its space lost): before that line, as with the space;
            // with no context (-U0), a blank line after the hunk leaves them after the header's line.
            const auto patchedText = [&](const char* before, const std::string& hunk) {
                write("blank.fm", before);
                const pg::ChatAgent::McpResult r = edit(input({ { "files", juce::String("--- a/blank.fm\n+++ b/blank.fm\n" + hunk) } }));
                return r.isError ? "refused: " + toolText(r) : fileText("blank.fm");
            };
            P.eq("multi.diff_blank_context_after", patchedText("a\n\nb\n", "@@ -2 +2,2 @@\n+X\n\n") == "a\nX\n\nb\n"
                                                       && patchedText("a\n\nb\n", "@@ -2 +2,2 @@\n+X\n \n") == "a\nX\n\nb\n"
                                                       && patchedText("\n", "@@ -1 +1,2 @@\n+// d\n\n") == "// d\n\n" ? 1 : 0, 1);
            P.eq("multi.diff_no_context_blank_after", patchedText("a\n\nb\n", "@@ -1,0 +2 @@\n+X\n\n") == "a\nX\n\nb\n" ? 1 : 0, 1);
            // A new side with no line end: the occurrence that ends the file, whatever line its header says; where no
            // occurrence does (a line added below since), or for lines put in before others, the line end stays.
            const std::string noEnd = "\\ No newline at end of file\n";
            P.eq("multi.diff_new_end_at_the_end", patchedText("a\n}\nb\nc\n}\n", "@@ -2 +2 @@\n-}\n+}\n" + noEnd) == "a\n}\nb\nc\n}" ? 1 : 0, 1);
            P.eq("multi.diff_new_end_never_joins", patchedText("a\n}\nb\n", "@@ -2 +2 @@\n-}\n+};\n" + noEnd) == "a\n};\nb\n"
                                                       && patchedText("a\nb\nc\n", "@@ -2,0 +3 @@\n+last\n" + noEnd) == "a\nb\nlast\nc\n" ? 1 : 0, 1);
            // A hunk whose old lines occur three times, each with lines after it: the occurrence nearest its @@ line, the
            // second, alone changes. In another file a first hunk adds 8 lines, so the next hunk's @@ line (the old file's
            // numbering) finds the second of two occurrences only as the hunk before it moved it.
            write("rep.fm", "// rep\nx = 1;\ny = 2;\nz = 0;\n// mid\nx = 1;\ny = 2;\nz = 0;\n// late\nx = 1;\ny = 2;\nz = 0;\n");
            const std::string movedText = "// two\na = 1;\nb = 2;\n// 4\n// 5\n// 6\n// 7\n// 8\n// 9\na = 1;\nb = 2;\n// end\n";
            write("moved.fm", movedText);
            std::string addedLines, plus;
            for (int k = 1; k <= 8; ++k)
            {
                addedLines += "// added " + std::to_string(k) + "\n";
                plus += "+// added " + std::to_string(k) + "\n";
            }
            const pg::ChatAgent::McpResult nearest = edit(input({ { "files", juce::String("--- a/rep.fm\n+++ b/rep.fm\n@@ -6,2 +6,2 @@\n x = 1;\n-y = 2;\n+y = 3;\n"
                                                                                       "--- a/moved.fm\n+++ b/moved.fm\n@@ -1 +1,9 @@\n // two\n" + plus
                                                                                       + "@@ -10,2 +18,2 @@\n a = 1;\n-b = 2;\n+b = 3;\n") } }));
            P.eq("multi.diff_nearest", !nearest.isError
                                           && fileText("rep.fm") == "// rep\nx = 1;\ny = 2;\nz = 0;\n// mid\nx = 1;\ny = 3;\nz = 0;\n// late\nx = 1;\ny = 2;\nz = 0;\n"
                                           && fileText("moved.fm") == "// two\n" + addedLines + "a = 1;\nb = 2;\n// 4\n// 5\n// 6\n// 7\n// 8\n// 9\na = 1;\nb = 3;\n// end\n"
                                       ? 1 : 0, 1);
            // A diff never drops a line that could be part of the change: a context line that lost its space (a "}" in
            // column 0) or was indented with a tab ends its hunk, and the -/+ lines after it are refused, naming it; an
            // @@ line that is no hunk's header is refused; so are git's header-only blocks (a rename, an empty file made).
            const std::string strays = "// strays\nfloat f(float x) {\n    return x;\n}\nfloat g = 1;\n";
            write("strays.fm", strays);
            const auto refusedDiff = [&](const std::string& patch, const std::string& because) {
                const pg::ChatAgent::McpResult r = edit(input({ { "files", juce::String(patch) } }));
                std::printf("edit_file files, a diff refused:\n%s\n", toolText(r).c_str());
                return r.isError && has(toolText(r), because + ". Nothing was changed.") && fileText("strays.fm") == strays;
            };
            const std::string head = "--- a/strays.fm\n+++ b/strays.fm\n";
            P.eq("multi.diff_stray_line", refusedDiff(head + "@@ -2,4 +2,4 @@\n float f(float x) {\n-    return x;\n+    return -x;\n}\n-float g = 1;\n+float g = 2;\n",
                                                  "strays.fm (@@ -2): `}` is not a context, - or + line (a context line starts with a space)")
                                              && refusedDiff(head + "@@ -2,4 +2,4 @@\n float f(float x) {\n-    return x;\n+    return -x;\n\t}\n-float g = 1;\n+float g = 2;\n",
                                                         "strays.fm (@@ -2): `\\t}` is not a context, - or + line (a context line starts with a space)")
                                          ? 1 : 0, 1);
            P.eq("multi.diff_bare_hunk_header", refusedDiff(head + "@@\n-float g = 1;\n+float g = 2;\n@@ -2,2 +2,2 @@\n float f(float x) {\n-    return x;\n+    return -x;\n",
                                                        "strays.fm: `@@` is not a hunk's header (@@ -<line>,<count> +<line>,<count> @@)")
                                                    ? 1 : 0, 1);
            P.eq("multi.diff_header_only_refused",
                 refusedDiff("diff --git a/old.fm b/new.fm\nsimilarity index 100%\nrename from old.fm\nrename to new.fm\n" + head + "@@ -5 +5 @@\n-float g = 1;\n+float g = 2;\n",
                         "The diff renames old.fm to new.fm: rename_file does that")
                         && refusedDiff(head + "@@ -5 +5 @@\n-float g = 1;\n+float g = 2;\ndiff --git a/empty.fm b/empty.fm\nnew file mode 100644\nindex 0000000..e69de29\n",
                                    "The diff makes a new file, empty.fm: write_file does that")
                     ? 1 : 0, 1);
            // The list written as a string (its JSON): read as the list; a string that starts with [ but is no list is
            // refused as such, never read as a diff.
            const pg::ChatAgent::McpResult asString = edit(input({ { "files", "[{\"name\":\"strays.fm\",\"old_text\":\"float g = 1;\",\"new_text\":\"float g = 2;\"}]" } }));
            const pg::ChatAgent::McpResult badString = edit(input({ { "files", " [{\"name\": \"strays.fm\"" } }));
            P.eq("multi.list_as_string", !asString.isError && has(toolText(asString), "- strays.fm: 1 edit; now 5 lines") && has(fileText("strays.fm"), "float g = 2;\n")
                                             && badString.isError
                                             && has(toolText(badString), "files is a list of files or a unified diff: this string starts with [ but is no JSON list.")
                                         ? 1 : 0, 1);
            // A diff of 42 hunks for one file goes in one call (hunks have a cap of their own, past edits' 32).
            std::string manyBefore, manyAfter, manyDiff = "--- a/many.fm\n+++ b/many.fm\n";
            for (int k = 1; k <= 50; ++k)
            {
                manyBefore += "float m" + std::to_string(k) + " = " + std::to_string(k) + ";\n";
                manyAfter += "float m" + std::to_string(k) + " = " + (k <= 42 ? "-" : "") + std::to_string(k) + ";\n";
                if (k <= 42)
                    manyDiff += "@@ -" + std::to_string(k) + " +" + std::to_string(k) + " @@\n-float m" + std::to_string(k) + " = " + std::to_string(k)
                              + ";\n+float m" + std::to_string(k) + " = -" + std::to_string(k) + ";\n";
            }
            write("many.fm", manyBefore);
            const pg::ChatAgent::McpResult manyHunks = edit(input({ { "files", juce::String(manyDiff) } }));
            P.eq("multi.diff_many_hunks", !manyHunks.isError && has(toolText(manyHunks), "- many.fm: 42 hunks; now 50 lines") && fileText("many.fm") == manyAfter ? 1 : 0, 1);

            // Undo through several of Claude's multi-file changes: each one step across its tabs, whatever came between.
            // Two changes of notes.fm and other.fm, after an edit of notes.fm alone: Cmd-Z twice in notes.fm undoes both
            // changes in both files; once more, notes.fm's own edit; Cmd-Shift-Z redoes that, and then each change in both
            // (the second Cmd-Shift-Z finds the first change though notes.fm's history went back past it and came again);
            // Cmd-Y redoes too.
            write("notes.fm", notes);
            write("other.fm", other);
            std::string ownEdited = notes;
            ownEdited.replace(ownEdited.find(lineOf(1)), lineOf(1).size(), "float v1(float x) { return 0.0f; }");
            (void)edit(input({ { "name", "notes.fm" }, { "old_text", juce::String(lineOf(1)) }, { "new_text", "float v1(float x) { return 0.0f; }" } }));
            (void)edit(input({ { "files", both } }));
            std::string firstNotes = ownEdited;
            firstNotes.replace(firstNotes.find(lineOf(2)), lineOf(2).size(), "float v2(float x) { return -x; }");
            firstNotes.replace(firstNotes.find(lineOf(9)), lineOf(9).size(), "float v9(float x) { return -x; }");
            const pg::ChatAgent::McpResult second = edit(input({ { "files", files({ input({ { "name", "notes.fm" }, { "old_text", juce::String(lineOf(5)) },
                                                                                            { "new_text", "float v5(float x) { return 5.0f; }" } }),
                                                                                    input({ { "name", "other.fm" }, { "old_text", "// other.fm" },
                                                                                            { "new_text", "// the other file" } }) }) } }));
            std::string secondNotes = firstNotes, secondOther = otherEdited;
            secondNotes.replace(secondNotes.find(lineOf(5)), lineOf(5).size(), "float v5(float x) { return 5.0f; }");
            secondOther.replace(0, 11, "// the other file");
            const bool bothSecond = !second.isError && fileText("notes.fm") == secondNotes && fileText("other.fm") == secondOther;
            keysIn("notes.fm", "cmd+z");
            const bool secondUndone = fileText("notes.fm") == firstNotes && fileText("other.fm") == otherEdited;
            keysIn("notes.fm", "cmd+z");
            const bool firstUndone = fileText("notes.fm") == ownEdited && fileText("other.fm") == other;
            P.eq("multi.undo_through_changes", bothSecond && secondUndone && firstUndone ? 1 : 0, 1);
            keysIn("notes.fm", "cmd+z");
            const bool ownUndone = fileText("notes.fm") == notes && fileText("other.fm") == other;
            keysIn("notes.fm", "cmd+shift+z");
            const bool ownRedone = fileText("notes.fm") == ownEdited && fileText("other.fm") == other;
            keysIn("notes.fm", "cmd+shift+z");
            const bool firstRedone = fileText("notes.fm") == firstNotes && fileText("other.fm") == otherEdited;
            keysIn("notes.fm", "cmd+y");
            P.eq("multi.redo_after_own_steps", ownUndone && ownRedone && firstRedone && fileText("notes.fm") == secondNotes
                                                   && fileText("other.fm") == secondOther ? 1 : 0, 1);

            // In a netlist's Schematic view: a change of tone.cir (a part added) and notes.fm, then Cmd-Z there undoes
            // both and the drawing loses the part; Cmd-Shift-Z gives both back, and the part.
            write("notes.fm", notes);
            {
                const funkgui::Point t = panel.centreOfTab(tabOf("tone.cir"));
                host.click(t.x, t.y);
                host.tick(1);
            }
            panel.setSchematic(true);
            host.settle();
            const std::string toneBefore = fileText("tone.cir");
            const pg::ChatAgent::McpResult drawnEdit = edit(input({ { "files", files({ input({ { "name", "tone.cir" }, { "old_text", "C2     b  0  22n" },
                                                                                               { "new_text", "C2     b  0  22n\nR9     b  0  1k" } }),
                                                                                       input({ { "name", "notes.fm" }, { "old_text", juce::String(lineOf(3)) },
                                                                                               { "new_text", "float v3(float x) { return 3.0f; }" } }) }) } }));
            pg::ui::SchematicView& sv = panel.schematic();
            const bool drewR9 = !drawnEdit.isError && panel.schematicShown() && sv.file() == "tone.cir" && sv.drawing().part("R9") >= 0;
            host.keys("cmd+z");
            host.tick(2);
            const bool schematicUndone = fileText("tone.cir") == toneBefore && fileText("notes.fm") == notes && sv.drawing().part("R9") < 0;
            host.keys("cmd+shift+z");
            host.tick(2);
            P.eq("multi.schematic_one_step", drewR9 && schematicUndone && has(fileText("tone.cir"), "\nR9     b  0  1k") && has(fileText("notes.fm"), "return 3.0f;")
                                                 && sv.drawing().part("R9") >= 0 ? 1 : 0, 1);
            panel.setSchematic(false);
            host.settle();

            // A session loaded over two open tabs whose texts it changes (a host's setStateInformation, in a processor of
            // its own, as a load restores the chat too): one Cmd-Z gives both back.
            {
                pg::Processor loader;
                pg::Draft ld;
                ld.files = { saved.files.front(), { "notes.fm", notes }, { "other.fm", other } };
                ld.active = 1;
                loader.editorPort().setDraft(ld);
                juce::MemoryBlock session;
                loader.getStateInformation(session);
                ld.files[1].text = notesEdited;
                ld.files[2].text = otherEdited;
                loader.editorPort().setDraft(ld);
                pg::ui::Panel lp(loader.ports(), loader.editorPort());
                funkgui::HeadlessHost lh(lp, 0, 1.0f);
                lh.settle();
                const auto loaderText = [&](const std::string& name) {
                    const pg::Draft now = loader.editorPort().draft();
                    const pg::SourceFile* f = pg::findFile(now.files, name);
                    return f == nullptr ? std::string() : f->text;
                };
                loader.setStateInformation(session.getData(), static_cast<int>(session.getSize()));
                for (int k = 0; k < 40 && lp.editor().text() != loaderText(lp.fileName(lp.activeFile())); ++k)
                {
                    loader.poll();
                    lh.tick(1);
                }
                const bool loaded = loaderText("notes.fm") == notes && loaderText("other.fm") == other && lp.editor().text() == notes;
                const funkgui::Rect eb = lp.editor().bounds();
                lh.click(eb.centreX(), eb.centreY());
                lh.keys("cmd+z");
                lh.tick(2);
                P.eq("multi.session_one_step", loaded && loaderText("notes.fm") == notesEdited && loaderText("other.fm") == otherEdited ? 1 : 0, 1);
            }

            // A fresh start (an example's) ends every group: after it, Cmd-Z in one of the files changes neither.
            (void)edit(input({ { "files", both } }));
            const pg::Sources fresh = { processor.editorPort().draft().files.front(), { "notes.fm", "// fresh notes\n" }, { "other.fm", "// fresh other\n" } };
            if (!panel.startAfresh(fresh, "a fresh start", "Start afresh"))
                host.chooseMenuItem(1);
            settle();
            const bool started = fileText("notes.fm") == "// fresh notes\n" && fileText("other.fm") == "// fresh other\n";
            keysIn("notes.fm", "cmd+z");
            P.eq("multi.fresh_start_ends_groups", started && fileText("notes.fm") == "// fresh notes\n" && fileText("other.fm") == "// fresh other\n" ? 1 : 0, 1);
        }
        // A pattern whose states are many, over a long line: the search stops at its steps (a tenth of a second or so),
        // and says where and what to do, in one file and in every file.
        {
            pg::Draft ld;
            ld.files = { saved.files.front(), { "long.fm", "// " + std::string(30000, 'a') + "\n" } };
            processor.editorPort().setDraft(ld);
            const auto t0 = std::chrono::steady_clock::now();
            const std::string inOne = toolText(agent.mcpCall("read_file", input({ { "name", "long.fm" }, { "find", "a{1000}b" }, { "regex", true } })));
            const std::string inAll = toolText(agent.mcpCall("read_file", input({ { "find", "a{1000}b" }, { "regex", true } })));
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            std::printf("a pattern of many states over 30,000 characters, twice: %.0f ms\n%s%s", ms, inOne.c_str(), inAll.c_str());
            const std::string costly = "this pattern takes more than 20 million steps over so much text; a simpler one, or ";
            P.eq("files.find_regex_stops", has(inOne, "; the search stopped at line 1: " + costly + "from and lines, searches the rest.\n")
                                               && inAll == "No line found yet: the search stopped at long.fm's line 1: " + costly
                                                             + "a file's name with from and lines, searches the rest.\n"
                                               && ms < 4000.0 ? 1 : 0, 1);

            // A line longer than a part read may show (12,000 characters): shown cut where a character starts, with its
            // length, and a whole read named as the way to it all (never "read from 1" again, which shows the same).
            const std::string partRead = toolText(agent.mcpCall("read_file", input({ { "name", "long.fm" }, { "from", 1 }, { "lines", 1 } })));
            const std::string foundOne = toolText(agent.mcpCall("read_file", input({ { "name", "long.fm" }, { "find", "// aaa" } })));
            const std::string foundAll = toolText(agent.mcpCall("read_file", input({ { "find", "aaaaaaaa" } })));
            const std::string longSaid = "line 1 is 30003 characters long: cut here; read_file with no from, lines or find gives the whole file";
            std::printf("a 30,003-character line read in part: %s\n%s\n%s\n", partRead.substr(partRead.size() - std::min<std::size_t>(partRead.size(), 200)).c_str(),
                        foundOne.substr(foundOne.size() - std::min<std::size_t>(foundOne.size(), 200)).c_str(),
                        foundAll.substr(foundAll.size() - std::min<std::size_t>(foundAll.size(), 200)).c_str());
            P.eq("files.long_line_range", has(partRead, "1\t// aaaa") && has(partRead, longSaid) && !has(partRead, "read from 1 for the rest")
                                              && partRead.size() <= 12200 ? 1 : 0, 1);
            P.eq("files.long_line_find", has(foundOne, "1\t// aaaa") && has(foundOne, longSaid) && !has(foundOne, "give find")
                                             && foundOne.size() <= 12200 ? 1 : 0, 1);
            P.eq("files.long_line_find_all", has(foundAll, "1\t// aaaa") && has(foundAll, longSaid) && !has(foundAll, "give find")
                                                 && foundAll.size() <= 12200 ? 1 : 0, 1);
            // A long line among a find's context lines, and with skip: cut as well, then the skip (and the context) that
            // read the lines found after it without that line again.
            {
                pg::Draft cd;
                cd.files = { saved.files.front(), { "ctx.fm", "int hit1;\n// " + std::string(30000, 'b') + "\nint hit3;\n\nint hit5;\n" } };
                processor.editorPort().setDraft(cd);
                const std::string ctxSaid = "line 2 is 30003 characters long: cut here; read_file with no from, lines or find gives the whole file)\n";
                const std::string inContext = toolText(agent.mcpCall("read_file", input({ { "name", "ctx.fm" }, { "find", "int hit" }, { "context", 1 } })));
                const std::string skipped = toolText(agent.mcpCall("read_file", input({ { "name", "ctx.fm" }, { "find", "int hit" }, { "context", 1 }, { "skip", 1 } })));
                const std::string everyFile = toolText(agent.mcpCall("read_file", input({ { "find", "int hit" }, { "context", 1 } })));
                const std::string onFrom = toolText(agent.mcpCall("read_file", input({ { "name", "ctx.fm" }, { "find", "int hit" }, { "context", 0 }, { "skip", 1 } })));
                std::printf("a long line among a find's context lines:\n%s\n%s\n%s\n", inContext.substr(inContext.size() - std::min<std::size_t>(inContext.size(), 300)).c_str(),
                            skipped.substr(skipped.size() - std::min<std::size_t>(skipped.size(), 300)).c_str(),
                            everyFile.substr(everyFile.size() - std::min<std::size_t>(everyFile.size(), 300)).c_str());
                const std::string after = "(2 more after line 2: call again with skip=1 and context=0)\n";
                const auto endsWith = [](const std::string& t, const std::string& e) { return t.size() >= e.size() && t.compare(t.size() - e.size(), e.size(), e) == 0; };
                P.eq("files.long_line_context", has(inContext, "\n1\tint hit1;\n2\t// bbbb") && endsWith(inContext, ctxSaid + after)
                                                    && inContext.size() <= 12200 ? 1 : 0, 1);
                P.eq("files.long_line_skip", has(skipped, ", after the first 1:\n2\t// bbbb") && endsWith(skipped, ctxSaid + after)
                                                 && skipped.size() <= 12200 ? 1 : 0, 1);
                P.eq("files.long_line_every_file", has(everyFile, "\n1\tint hit1;\n2\t// bbbb") && endsWith(everyFile, ctxSaid + after)
                                                       && everyFile.size() <= 12200 ? 1 : 0, 1);
                P.eq("files.long_line_read_on", has(onFrom, "\n3\tint hit3;\n--\n5\tint hit5;\n") && !has(onFrom, "bbbb") ? 1 : 0, 1);
            }

            // Stopped partway with a line found before: none is said only of the files searched to their end, and what
            // was not searched is named (the rest of the file it stopped in, and the files after it).
            pg::Draft zd;
            zd.files = { saved.files.front(), { "z1.fm", "// zebra\n" }, ld.files.back(), { "z2.fm", "// zebra\n" } };
            processor.editorPort().setDraft(zd);
            const std::string cutShort = toolText(agent.mcpCall("read_file", input({ { "find", "zebra|a{1000}b" }, { "regex", true } })));
            const std::string cutNone = toolText(agent.mcpCall("read_file", input({ { "find", "a{1000}b" }, { "regex", true } })));
            std::printf("%s%s", cutShort.c_str(), cutNone.c_str());
            P.eq("files.find_every_stopped", has(cutShort, "1 line matches \"zebra|a{1000}b\" (z1.fm 1; none in the other file searched; not searched: "
                                                           "long.fm from line 1, z2.fm), with 2 lines around each:\nz1.fm: 1 line, version ")
                                                 && has(cutShort, "; line 1:\n1\t// zebra\n(the search stopped at long.fm's line 1: " + costly)
                                                 && !has(cutShort, "z2.fm: ")
                                                 && cutNone == "No line found yet: the search stopped at long.fm's line 1 (z2.fm not searched): " + costly
                                                                   + "a file's name with from and lines, searches the rest.\n"
                                             ? 1 : 0, 1);

            // The steps are one budget for the call, across lines and files: a{1000}b over lines of 2,000 a's, eight in
            // each of two files (neither file alone spends 20 million), stops in the second, at the line where what the
            // lines before it (and the program's) left runs out.
            pg::regex::Regex costs = pg::regex::Regex::compile("a{1000}b");
            const auto cost = [&](std::string_view l) {
                std::uint64_t left = std::uint64_t(1) << 40;
                (void)costs.search(l, left);
                return (std::uint64_t(1) << 40) - left;
            };
            const std::string row(2000, 'a');
            std::string eight;
            for (int k = 0; k < 8; ++k)
                eight += row + "\n";
            std::uint64_t before = 0;                                  // the program's lines first
            for (std::string_view t = saved.files.front().text; !t.empty();)
            {
                const std::size_t nl = std::min(t.find('\n'), t.size());
                std::string_view l = t.substr(0, nl);
                if (!l.empty() && l.back() == '\r')
                    l.remove_suffix(1);
                before += cost(l);
                t.remove_prefix(std::min(nl + 1, t.size()));
            }
            const std::uint64_t each = cost(row), budget = 20'000'000;
            const std::uint64_t at = before < budget ? (budget - before) / each + 1 - 8 : 0;   // b.fm's line
            pg::Draft sd;
            sd.files = { saved.files.front(), { "a.fm", eight }, { "b.fm", eight } };
            processor.editorPort().setDraft(sd);
            const std::string shared = toolText(agent.mcpCall("read_file", input({ { "find", "a{1000}b" }, { "regex", true } })));
            std::printf("%llu steps a line, %llu before them: %s", static_cast<unsigned long long>(each), static_cast<unsigned long long>(before),
                        shared.c_str());
            P.eq("files.regex_steps_shared", 8 * each < budget && at > 1 && at <= 8
                                                 && shared == "No line found yet: the search stopped at b.fm's line " + std::to_string(at) + ": " + costly
                                                                  + "a file's name with from and lines, searches the rest.\n"
                                             ? 1 : 0, 1);
        }
        // ASCII: Claude's text goes into the draft as the editor holds it (TextEditor::sanitise: printable ASCII, tabs
        // and LF), so the draft, its version and the tab are one text, the result says what changed, an edit_file on
        // that version is taken, and the editor giving its tabs back changes nothing and journals nothing as the user's.
        {
            processor.editorPort().setDraft(fd);
            host.tick(2);
            const std::string raw = juce::String::fromUTF8("// caf\xC3\xA9 \xE2\x86\x92 x\r\nfloat f(float x) { return x; }\n").toStdString();
            const std::string held = funkgui::TextEditor::sanitise(raw);
            const std::string wrote = toolText(call("write_file", input({ { "name", "notes.fm" }, { "content", juce::String::fromUTF8(raw.c_str()) } })));
            std::printf("write_file of non-ASCII text:\n%s\n", wrote.c_str());
            const std::string v = versionIn(wrote);
            P.eq("ascii.draft_held", fileText("notes.fm") == held && held == "// caf? ? x\nfloat f(float x) { return x; }\n" ? 1 : 0, 1);
            P.eq("ascii.write_says", has(wrote, "CR LF line ends read as LF; 2 characters outside ASCII became '?', as the editor holds ASCII") ? 1 : 0, 1);
            P.eq("ascii.version_held", !v.empty() && versionIn(toolText(call("read_file", input({ { "name", "notes.fm" } })))) == v ? 1 : 0, 1);
            P.eq("ascii.tab_is_draft", panel.editor().text() == fileText("notes.fm") ? 1 : 0, 1);
            const std::string asciiEdit = toolText(call("edit_file", input({ { "name", "notes.fm" }, { "old_text", "return x;" },
                                                                          { "new_text", juce::String::fromUTF8("return -x; // \xC2\xB5") },
                                                                          { "expected", juce::String(v) } })));
            std::printf("edit_file of non-ASCII text on that version:\n%s\n", asciiEdit.c_str());
            P.eq("ascii.expected_holds", has(asciiEdit, "Edited notes.fm") && has(asciiEdit, "1 character outside ASCII became '?'")
                                             && has(fileText("notes.fm"), "return -x; // ?") ? 1 : 0, 1);
            const auto tokenOf = [](const std::string& status) {
                const std::size_t at = status.rfind("Token: ");
                return at == std::string::npos ? std::string() : status.substr(at + 7, status.find(' ', at + 7) - at - 7);
            };
            const std::string token = tokenOf(toolText(agent.mcpCall("get_status", input({}))));
            pg::Draft given = processor.editorPort().draft();   // as the editor's tabs hold it
            for (pg::SourceFile& f : given.files)
                f.text = funkgui::TextEditor::sanitise(f.text);
            const bool same = given.files == processor.editorPort().draft().files;
            processor.editorPort().setDraft(given);
            processor.poll();
            const std::string since = toolText(agent.mcpCall("get_status", input({ { "since", juce::String(token) } })));
            std::printf("get_status since, after the editor gave its tabs back:\n%s\n", since.c_str());
            P.eq("ascii.push_changes_nothing", same && !token.empty() && has(since, "Nothing changed since your last look") ? 1 : 0, 1);
        }
        // REPLACE: edit_file's find, every match replaced by new_text: in one file and in every file (one write of the
        // draft, one step Cmd-Z undoes in each file's tab, the tool's row naming them), with regex (new_text as it is:
        // no $1), a netlist's *@ lines untouched, all or none (a pattern past its steps in a later file, more than 2,000,
        // a named file's `expected` after the user's edit), the user's typing between the read and the write kept and
        // the replacement run on it, the refusals in words, an edit of a file seen seen, and a new_text outside ASCII
        // held as the editor holds it.
        {
            const std::string aText = "float zq_gain = 1.0f;\nfloat b = zq_gain * 2.0f; // zq_gain\n";
            const std::string bText = "// uses zq_gain\nfloat c = zq_gain;\n";
            const std::string cirText = "* pedal.cir: a test\nRzq_gain in out 10k\n*@ part Rzq_gain 2,3 r0\n.end\n";
            pg::Draft rd;
            rd.files = { saved.files.front(), { "a.fm", aText }, { "b.fm", bText }, { "pedal.cir", cirText } };
            rd.active = 1;
            processor.editorPort().setDraft(rd);
            const auto sync = [&] {
                processor.poll();
                for (int k = 0; k < 40; ++k)
                {
                    host.tick(1);
                    const int a = panel.activeFile();
                    if (a >= 0 && panel.editor().text() == fileText(panel.fileName(a)))
                        break;
                }
            };
            sync();
            const auto replace = [&](const juce::var& in) {
                const pg::ChatAgent::McpResult r = agent.mcpCall("edit_file", in);
                sync();
                return r;
            };
            const auto swapped = [](std::string t, const std::string& from, const std::string& to) {
                for (std::size_t p = t.find(from); p != std::string::npos; p = t.find(from, p + to.size()))
                    t.replace(p, from.size(), to);
                return t;
            };
            const bool programFree = saved.files.front().text.find("zq_") == std::string::npos;

            // One file: every match in it, the result its count, lines and version and the lines changed.
            const pg::ChatAgent::McpResult inA = replace(input({ { "name", "a.fm" }, { "find", "zq_gain" }, { "new_text", "zq_level" } }));
            std::printf("edit_file find in a.fm:\n%s", toolText(inA).c_str());
            const std::string aLevel = swapped(aText, "zq_gain", "zq_level");
            P.eq("replace.one_file", !inA.isError && programFree
                                         && toolText(inA).rfind("Replaced 3 matches of \"zq_gain\" in a.fm (lines 1, 2), one step the user can undo; now 2 lines, version ", 0) == 0
                                         && has(toolText(inA), ".\nThe lines changed:\n1\tfloat zq_level = 1.0f;\n2\tfloat b = zq_level * 2.0f; // zq_level\n")
                                         && fileText("a.fm") == aLevel && fileText("b.fm") == bText ? 1 : 0, 1);

            // Every file: a.fm, b.fm and the netlist's part line (its *@ line as it was), in one write of the draft.
            int writes = 0;
            agent.setFileWriteHookForTests([&](int) { ++writes; });
            const pg::ChatAgent::McpResult every = replace(input({ { "find", "zq_" }, { "new_text", "zz_" } }));
            agent.setFileWriteHookForTests(nullptr);
            std::printf("edit_file find in every file:\n%s", toolText(every).c_str());
            const std::string aZ = swapped(aLevel, "zq_", "zz_"), bZ = swapped(bText, "zq_", "zz_");
            const std::string cirZ = "* pedal.cir: a test\nRzz_gain in out 10k\n*@ part Rzq_gain 2,3 r0\n.end\n";
            P.eq("replace.every_file", !every.isError
                                           && toolText(every).rfind("Replaced 6 matches of \"zq_\" in 3 files, one step the user can undo:\n- a.fm: 3 (lines 1, 2); now 2 "
                                                                    "lines, version ", 0) == 0
                                           && has(toolText(every), "\n- b.fm: 2 (lines 1, 2); now 2 lines, version ")
                                           && has(toolText(every), "\n- pedal.cir: 1 (line 2); now 4 lines, version ")
                                           && has(toolText(every), "\npedal.cir:\n2\tRzz_gain in out 10k\n") && fileText("a.fm") == aZ
                                           && fileText("b.fm") == bZ && fileText("pedal.cir") == cirZ ? 1 : 0, 1);
            P.eq("replace.layout_untouched", has(fileText("pedal.cir"), "\n*@ part Rzq_gain 2,3 r0\n") ? 1 : 0, 1);
            P.eq("replace.one_write", writes == 1
                                          && lastText(agent.chatState(), pg::ChatEntry::Kind::tool) == "replaced 6 matches of \"zq_\" in a.fm, b.fm and pedal.cir"
                                      ? 1 : 0, 1);
            // One step: Cmd-Z in b.fm's tab undoes it in all three files (the editor merged one change of the draft).
            {
                int tab = -1;
                for (int i = 0; i < panel.fileCount(); ++i)
                    if (panel.fileName(i) == "b.fm")
                        tab = i;
                const funkgui::Point t = panel.centreOfTab(tab);
                host.click(t.x, t.y);
                host.tick(1);
                const funkgui::Rect eb = panel.editor().bounds();
                host.click(eb.centreX(), eb.centreY());
                host.keys("cmd+z");
                host.tick(2);
                processor.poll();
                P.eq("replace.one_undo_step", tab >= 0 && fileText("a.fm") == aLevel && fileText("b.fm") == bText && fileText("pedal.cir") == cirText ? 1 : 0, 1);
                host.tick(130);                          // the key's pause: a write's file shows at once again (Panel::typing)
                processor.editorPort().setDraft(rd);
                sync();
            }

            // regex: a pattern's matches, new_text as it is ($1 no group's: nothing is captured), the longest at the
            // leftmost place.
            const pg::ChatAgent::McpResult numbers = replace(input({ { "name", "a.fm" }, { "find", "[0-9]+\\.[0-9]+f" }, { "regex", true }, { "new_text", "0.5f" } }));
            const pg::ChatAgent::McpResult dollar = replace(input({ { "name", "b.fm" }, { "find", "(zq)_gain" }, { "regex", true }, { "new_text", "$1" } }));
            const pg::ChatAgent::McpResult longest = replace(input({ { "name", "a.fm" }, { "find", "zq|zq_gain" }, { "regex", true }, { "new_text", "g" } }));
            P.eq("replace.regex", !numbers.isError && has(toolText(numbers), "Replaced 2 matches of \"[0-9]+\\.[0-9]+f\" in a.fm (lines 1, 2)") && !dollar.isError
                                      && fileText("b.fm") == "// uses $1\nfloat c = $1;\n" && !longest.isError
                                      && fileText("a.fm") == "float g = 0.5f;\nfloat b = g * 0.5f; // g\n" ? 1 : 0, 1);
            processor.editorPort().setDraft(rd);
            sync();

            // All or none: a pattern whose steps run out in pedal.cir, after matches in a.fm and b.fm, changes nothing;
            // so do 2,001 matches.
            pg::Draft heavy = rd;
            std::string rows;
            for (int k = 0; k < 24; ++k)
                rows += "* " + std::string(2000, 'a') + "\n";
            heavy.files[3].text = cirText + rows;
            processor.editorPort().setDraft(heavy);
            sync();
            const pg::ChatAgent::McpResult spent = replace(input({ { "find", "zq_gain|a{1000}b" }, { "regex", true }, { "new_text", "x" } }));
            std::printf("edit_file find past its steps:\n%s\n", toolText(spent).c_str());
            P.eq("replace.steps_none", spent.isError && has(toolText(spent), "Nothing was changed: the search stopped at pedal.cir's line ")
                                           && fileText("a.fm") == aText && fileText("b.fm") == bText ? 1 : 0, 1);
            pg::Draft lots = rd;
            lots.files[2].text = bText + std::string(2001, 'q') + "\n";
            processor.editorPort().setDraft(lots);
            sync();
            const pg::ChatAgent::McpResult tooMany = replace(input({ { "find", "q" }, { "new_text", "w" } }));
            P.eq("replace.too_many_none", tooMany.isError && toolText(tooMany) == "find \"q\" matches more than 2000 times: give a longer text, or a file's name. Nothing was changed."
                                              && fileText("b.fm") == lots.files[2].text && fileText("a.fm") == aText ? 1 : 0, 1);
            processor.editorPort().setDraft(rd);
            sync();

            // expected: the named file's version holds; after the user's edit nothing is written, the edit kept.
            const std::string aVersion = versionIn(toolText(agent.mcpCall("read_file", input({ { "name", "a.fm" } }))));
            pg::Draft userEdit = processor.editorPort().draft();
            for (pg::SourceFile& f : userEdit.files)
                if (f.name == "a.fm")
                    f.text += "// the user's zq_gain\n";
            processor.editorPort().setDraft(userEdit);
            sync();
            const pg::ChatAgent::McpResult guardedA = replace(input({ { "name", "a.fm" }, { "find", "zq_gain" }, { "new_text", "zq_level" },
                                                                     { "expected", juce::String(aVersion) } }));
            P.eq("replace.expected_none", guardedA.isError
                                              && has(toolText(guardedA), "a.fm changed since version " + aVersion + " (the user's edit, which is kept): nothing was written.")
                                              && fileText("a.fm") == aText + "// the user's zq_gain\n" ? 1 : 0, 1);
            processor.editorPort().setDraft(rd);
            sync();

            // The user's typing between the read and the write (planted in b.fm): kept, and the replacement run again on
            // it, in every file.
            agent.setFileWriteHookForTests([&](int attempt) {
                if (attempt > 0)
                    return;
                pg::Draft d = processor.editorPort().draft();
                for (pg::SourceFile& f : d.files)
                    if (f.name == "b.fm")
                        f.text += "// typed zq_gain meanwhile\n";
                processor.editorPort().setDraft(d);
            });
            const pg::ChatAgent::McpResult planted = replace(input({ { "find", "zq_gain" }, { "new_text", "zq_mix" } }));
            agent.setFileWriteHookForTests(nullptr);
            P.eq("replace.typing_kept", !planted.isError && has(toolText(planted), "Replaced 7 matches of \"zq_gain\" in 3 files")
                                            && fileText("b.fm") == swapped(bText, "zq_gain", "zq_mix") + "// typed zq_mix meanwhile\n"
                                            && fileText("a.fm") == swapped(aText, "zq_gain", "zq_mix") ? 1 : 0, 1);
            processor.editorPort().setDraft(rd);
            sync();

            // Refused, in words, nothing changed: no match (the closest line; one in another case named), find beside
            // old_text, a pattern it does not take, expected with no name, a find of two lines, no new_text.
            const pg::ChatAgent::McpResult noMatch = replace(input({ { "name", "a.fm" }, { "find", "zq_gian" }, { "new_text", "x" } }));
            const pg::ChatAgent::McpResult cased = replace(input({ { "find", "ZQ_GAIN" }, { "new_text", "x" } }));
            std::printf("edit_file find, none:\n%s\n%s\n", toolText(noMatch).c_str(), toolText(cased).c_str());
            P.eq("replace.none", noMatch.isError && toolText(noMatch).rfind("No line of a.fm holds \"zq_gian\" (find replaces in its own case).\nThe closest passage, line ", 0) == 0
                                     && has(toolText(noMatch), "Nothing was changed.") && cased.isError
                                     && has(toolText(cased), "In another case: a.fm lines 1, 2; b.fm lines 1, 2; pedal.cir line 2 (give find as they write it).")
                                 ? 1 : 0, 1);
            const pg::ChatAgent::McpResult beside = replace(input({ { "name", "a.fm" }, { "find", "zq_gain" }, { "old_text", "zq_gain" }, { "new_text", "x" } }));
            const pg::ChatAgent::McpResult badPattern = replace(input({ { "find", "(zq" }, { "regex", true }, { "new_text", "x" } }));
            const pg::ChatAgent::McpResult nameless = replace(input({ { "find", "zq_gain" }, { "new_text", "x" }, { "expected", "12345678" } }));
            const pg::ChatAgent::McpResult twoLines = replace(input({ { "find", "zq_gain\nfloat" }, { "new_text", "x" } }));
            const pg::ChatAgent::McpResult noNew = replace(input({ { "find", "zq_gain" } }));
            P.eq("replace.refused", beside.isError && has(toolText(beside), "not find with old_text") && badPattern.isError
                                        && has(toolText(badPattern), "is not a regex this search takes") && nameless.isError
                                        && has(toolText(nameless), "expected holds for a named file") && twoLines.isError
                                        && has(toolText(twoLines), "find matches within a line") && noNew.isError && has(toolText(noNew), "find needs new_text")
                                        && fileText("a.fm") == aText && fileText("b.fm") == bText && fileText("pedal.cir") == cirText ? 1 : 0, 1);

            // Seen: the chat's Claude saw b.fm whole (the state sent it); its replacement there leaves it seen, so the
            // next state names it unchanged.
            script->add(fake::Response::ok(fake::Sse().start().text("Looked.").end()));
            agent.send("look at b.fm");
            agent.waitIdle();
            script->add(fake::Response::ok(fake::Sse()
                                               .start()
                                               .tool("toolu_r1", "edit_file", input({ { "name", "b.fm" }, { "find", "zq_gain" }, { "new_text", "zq_drive" } }))
                                               .end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("Renamed.").end()));
            agent.send("rename zq_gain in b.fm");
            agent.waitIdle();
            processor.getParameters()[0]->setValueNotifyingHost(0.35f);
            script->add(fake::Response::ok(fake::Sse().start().text("Seen.").end()));
            agent.send("and now?");
            agent.waitIdle();
            std::string state;
            for (const auto& b : arr(messagesOf(script->body(script->postCount() - 1)).getLast().getProperty("content", {})))
                if (str(b, "text").rfind("<plugin_state>", 0) == 0)
                    state = str(b, "text");
            P.eq("replace.seen", fileText("b.fm") == swapped(bText, "zq_gain", "zq_drive")
                                     && has(state, "<file name=\"b.fm\" lines=\"2\" unchanged=\"true\"/>") ? 1 : 0, 1);

            // As the editor holds it: a new_text outside ASCII lands as TextEditor::sanitise makes it, in one file and in
            // every file, the result saying so for each file, the version given that text's, and the tab the draft.
            processor.editorPort().setDraft(rd);
            sync();
            const juce::String accented = juce::String::fromUTF8("zq_caf\xC3\xA9");
            const pg::ChatAgent::McpResult heldOne = replace(input({ { "name", "a.fm" }, { "find", "zq_gain" }, { "new_text", accented } }));
            std::printf("edit_file find with a new_text outside ASCII:\n%s", toolText(heldOne).c_str());
            const std::string aHeld = swapped(aText, "zq_gain", "zq_caf?");
            P.eq("replace.ascii_held", !heldOne.isError && fileText("a.fm") == aHeld && panel.editor().text() == aHeld ? 1 : 0, 1);
            P.eq("replace.ascii_says", has(toolText(heldOne), "; 3 characters outside ASCII became '?', as the editor holds ASCII.\nThe lines changed:\n1\tfloat zq_caf? = 1.0f;\n")
                                       ? 1 : 0, 1);
            P.eq("replace.ascii_version", !versionIn(toolText(heldOne)).empty()
                                              && versionIn(toolText(agent.mcpCall("read_file", input({ { "name", "a.fm" } })))) == versionIn(toolText(heldOne))
                                          ? 1 : 0, 1);
            const pg::ChatAgent::McpResult heldEvery = replace(input({ { "find", "zq_" }, { "new_text", juce::String::fromUTF8("z\xE2\x86\x92_") } }));
            std::printf("edit_file find in every file with a new_text outside ASCII:\n%s", toolText(heldEvery).c_str());
            P.eq("replace.ascii_every", !heldEvery.isError && fileText("a.fm") == swapped(aHeld, "zq_", "z?_")
                                            && fileText("b.fm") == swapped(bText, "zq_", "z?_")
                                            && has(toolText(heldEvery), "\n- a.fm: 3 (lines 1, 2); now 2 lines, version ")
                                            && has(toolText(heldEvery), "; 3 characters outside ASCII became '?', as the editor holds ASCII\n- b.fm: 2 ")
                                            && has(toolText(heldEvery), "; 2 characters outside ASCII became '?', as the editor holds ASCII\n")
                                        ? 1 : 0, 1);
        }
        processor.editorPort().setDraft(saved);
        host.tick(2);
    }

    // ---- SOUND, CHECKS, TUNE: a processor of their own, playing a program that sounds --------------------------------------------------------------------
    {
        pg::Processor sp;                                     // its program and its dials stay out of the rest
        pg::ChatAgent& sa = sp.chatAgent();
        auto ss = std::make_shared<fake::Script>();
        ss->models = script->models;
        sa.setTransport(std::make_unique<fake::Transport>(ss));
        // A turn that polls the message thread while it runs (a set_dial is applied there), until `posts` more requests went.
        const auto turn = [&](const std::string& message, int posts) {
            const int before = ss->postCount();
            sa.send(message);
            for (int k = 0; k < 6000 && (sa.chatState().busy || ss->postCount() < before + posts); ++k)
            {
                sp.poll();
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            sa.waitIdle();
            sp.poll();
            return before;
        };
        const auto lastUser = [&](int post) {
            const juce::Array<juce::var> m = messagesOf(ss->body(post));
            return m.isEmpty() ? juce::var() : m[m.size() - 1];
        };
        const auto resultText = [&](int post, int which = 0) {
            const juce::Array<juce::var> results = arr(lastUser(post).getProperty("content", {}));
            if (which >= results.size())
                return std::string();
            const juce::var c = results[which].getProperty("content", {});
            if (c.isString())
                return c.toString().toStdString();
            std::string out;
            for (const juce::var& b : arr(c))
                if (str(b, "type") == "text")
                    out += str(b, "text");
            return out;
        };
        const int dialSlot = 0;
        const char* const levelDial = pg::product::kIsInstrument ? "level" : "gain";
        {
            pg::Draft d;
            d.files = pg::singleFile(soundProgram());
            sp.editorPort().setDraft(d);
            sp.editorPort().run(d.files);
            sp.settle();
            P.eq("sound.program_plays", sp.editorPort().running() == d.files ? 1 : 0, 1);
            // The dials at the program's defaults (a run keeps a dial's value when the program before had one of its
            // name: the first example has a release).
            for (int c = 0; c < 2; ++c)
                if (sp.control(c).used)
                    sp.getParameters()[c]->setValueNotifyingHost(pg::normOf(sp.control(c), sp.control(c).def));
            sp.poll();
        }

        // ---- SOUND ---------------------------------------------------------------------------------------------------------
        {
            juce::var in = pg::product::kIsInstrument ? input({ { "notes", juce::Array<juce::var>{ 57 } } }) : input({ { "input", "sine" } });
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_s1", "view_sound", in).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("It rings cleanly.").end()));
            const int before = turn("show me the sound", 2);
            std::string data, about;
            const juce::Array<juce::var> results = arr(lastUser(before + 1).getProperty("content", {}));
            for (const juce::var& b : arr(results.isEmpty() ? juce::var() : results[0].getProperty("content", {})))
            {
                if (str(b, "type") == "image" && str(b.getProperty("source", {}), "media_type") == "image/png")
                    data = str(b.getProperty("source", {}), "data");
                if (str(b, "type") == "text")
                    about = str(b, "text");
            }
            std::printf("view_sound: %s\n", about.c_str());
            P.eq("sound.png", data.rfind("iVBORw0KGgo", 0) == 0 && data.size() > 20000 ? 1 : 0, 1);
            P.eq("sound.about", has(about, "A picture of the program's sound") && has(about, "spectrogram")
                                    && has(about, pg::product::kIsInstrument ? "Note 57" : "A sine of 220") ? 1 : 0, 1);
            {
                juce::MemoryOutputStream png;
                if (juce::Base64::convertFromBase64(png, juce::String(data)))
                    juce::File(juce::String(probe::outPath("plugin.chat.view_sound.png"))).replaceWithData(png.getData(), png.getDataSize());
                const juce::Image img = juce::ImageFileFormat::loadFrom(png.getData(), png.getDataSize());
                P.eq("sound.size", img.getWidth() == 1120 && img.getHeight() == 800 ? 1 : 0, 1);
            }
            const pg::ChatState st = sa.chatState();
            const pg::ChatEntry* entry = nullptr;
            for (const pg::ChatEntry& e : st.entries)
                if (e.kind == pg::ChatEntry::Kind::tool && e.text == "looked at the sound")
                    entry = &e;
            P.eq("sound.entry_picture", entry != nullptr && entry->pictures.size() == 1 && entry->pictures[0]->thumbWidth == 480
                                            && !entry->pictures[0]->thumb.empty() ? 1 : 0, 1);
            const std::string saved = sa.saveState();
            P.eq("sound.session_no_png", has(saved, "iVBORw0KGgo") ? 0 : 1, 1);
            P.eq("sound.session_thumbnail", has(saved, "sound.png") ? 1 : 0, 1);
            // A program that does not compile draws nothing, and says why.
            pg::Draft broken = sp.editorPort().draft();
            const pg::Draft good = broken;
            broken.files[0].text += "this is not FMinus\n";
            sp.editorPort().setDraft(broken);
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_s2", "view_sound", input({})).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("It does not compile.").end()));
            const int at = turn("and now?", 2);
            P.eq("sound.no_compile", has(resultText(at + 1), "It did not compile, so nothing was drawn") ? 1 : 0, 1);
            sp.editorPort().setDraft(good);
            // With a window: the picture shades it, and its words say what is over it.
            juce::var windowed = pg::product::kIsInstrument ? input({ { "notes", juce::Array<juce::var>{ 57 } } }) : input({ { "input", "sine" } });
            windowed.getDynamicObject()->setProperty("window", input({ { "from", 0.4 }, { "to", 0.9 } }));
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_s3", "view_sound", windowed).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("The middle is steady.").end()));
            const int w = turn("show me the middle", 2);
            std::string wdata, wabout;
            const juce::Array<juce::var> wresults = arr(lastUser(w + 1).getProperty("content", {}));
            for (const juce::var& b : arr(wresults.isEmpty() ? juce::var() : wresults[0].getProperty("content", {})))
            {
                if (str(b, "type") == "image" && str(b.getProperty("source", {}), "media_type") == "image/png")
                    wdata = str(b.getProperty("source", {}), "data");
                if (str(b, "type") == "text")
                    wabout = str(b, "text");
            }
            std::printf("view_sound with a window: %s\n", wabout.c_str());
            P.eq("sound.window_about", has(wabout, "The cyan lines (shaded on the waveform) are the window, 0.40 to 0.90 s: the "
                                                   "average spectrum and the RMS are over it.")
                                           && has(wabout, "Bottom left: the average spectrum in the window") ? 1 : 0, 1);
            {
                juce::MemoryOutputStream png;
                if (juce::Base64::convertFromBase64(png, juce::String(wdata)))
                    juce::File(juce::String(probe::outPath("plugin.chat.view_sound.window.png"))).replaceWithData(png.getData(), png.getDataSize());
                const juce::Image img = juce::ImageFileFormat::loadFrom(png.getData(), png.getDataSize());
                P.eq("sound.window_png", img.getWidth() == 1120 && img.getHeight() == 800 ? 1 : 0, 1);
            }
        }

        // ---- CHECKS --------------------------------------------------------------------------------------------------------
        {
            // One check that passes and one that fails until a dial moves.
            juce::Array<juce::var> checks;
            if constexpr (pg::product::kIsInstrument)
            {
                checks.add(input({ { "label", "A sensible level" }, { "metric", "rms_db" }, { "min", -40.0 }, { "max", -10.0 },
                                   { "notes", juce::Array<juce::var>{ 57 } } }));
                checks.add(input({ { "label", "Dies away quickly" }, { "metric", "release_s" }, { "max", 0.2 },
                                   { "notes", juce::Array<juce::var>{ 57 } } }));
            }
            else
            {
                checks.add(input({ { "label", "No boost" }, { "metric", "sine_gain_db" }, { "max", 1.0 } }));
                checks.add(input({ { "label", "Quieter by 6 dB" }, { "metric", "sine_gain_db" }, { "max", -6.0 } }));
            }
            const char* fixDial = pg::product::kIsInstrument ? "release" : "gain";
            const double fixValue = pg::product::kIsInstrument ? 0.1 : -8.0;
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_c1", "set_checks", input({ { "checks", checks } })).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Done.").end()));
            ss->add(fake::Response::ok(fake::Sse()
                                               .start()
                                               .tool("toolu_c2", "set_dial", input({ { "name", fixDial }, { "value", fixValue } }))
                                               .end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_c3", "run_program", input({})).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Fixed.").end()));
            const int before = turn("make it right", 5);
            const std::string setResult = resultText(before + 1);
            std::printf("set_checks: %s\n", setResult.c_str());
            // Claude reads the count and what fails (the card shows every check).
            P.eq("checks.set_result", has(setResult, "Set 2 checks") && has(setResult, "Checks: 1 of 2 pass")
                                          && has(setResult, "- FAIL ") && !has(setResult, "- pass ") ? 1 : 0, 1);
            // "Done." ended the turn while one failed: the next request carries the results as the user's line.
            const juce::var nudge = lastUser(before + 2);
            P.eq("checks.nudged", str(nudge, "role") == "user" && says(nudge, "(From the plugin: your checks, measured on the files and dials as they are now.\n")
                                      && says(nudge, "- FAIL ") ? 1 : 0, 1);
            P.eq("checks.history_valid", alternates(messagesOf(ss->body(before + 4))) ? 1 : 0, 1);
            const std::string runResult = resultText(before + 4);
            P.eq("checks.after_run", has(runResult, "Compiled in") && has(runResult, "Checks: 2 of 2 pass") && !has(runResult, "- pass ") ? 1 : 0, 1);
            // The same declarations as the program that played: one line, not the dials again.
            P.eq("run.dials_unchanged_one_line", has(runResult, pg::product::kIsInstrument ? "Its dials: unchanged (2).\n" : "Its dials: unchanged (1).\n")
                                                     && !has(runResult, "Its dials:\n") ? 1 : 0, 1);
            P.eq("checks.turn_ended", ss->postCount() == before + 5 && !sa.chatState().busy ? 1 : 0, 1);
            const pg::ChatState st = sa.chatState();
            int cards = 0;
            const pg::ChatEntry* card = nullptr;
            for (const pg::ChatEntry& e : st.entries)
                if (e.kind == pg::ChatEntry::Kind::checks)
                {
                    ++cards;
                    card = &e;
                }
            P.eq("checks.one_card_a_turn", cards, 1);
            P.eq("checks.card_rows", card != nullptr && card->checks.size() == 2 && card->checks[0].pass && card->checks[1].pass
                                         && has(card->text, "- pass ")
                                         && card->checks[1].label == (pg::product::kIsInstrument ? "Dies away quickly" : "Quieter by 6 dB") ? 1 : 0, 1);
            int notes = 0;
            for (const pg::ChatEntry& e : st.entries)
                notes += e.kind == pg::ChatEntry::Kind::note && has(e.text, "Claude goes on") ? 1 : 0;
            P.eq("checks.note", notes, 1);
            P.eq("checks.state", st.checks ? 1 : 0, 1);

            // run_program lists the dials again when their declarations change (a default here), and only then.
            {
                const pg::Draft was = sp.editorPort().draft();
                pg::Draft changed = was;
                std::string& t = changed.files[0].text;
                const std::string from = pg::product::kIsInstrument ? "[[fminus::default(0.5)]]" : "[[fminus::default(0)]]";
                t.replace(t.find(from), from.size(), pg::product::kIsInstrument ? "[[fminus::default(0.6)]]" : "[[fminus::default(1)]]");
                sp.editorPort().setDraft(changed);
                const std::string first = allText(sa.mcpCall("run_program", input({})));
                const std::string second = allText(sa.mcpCall("run_program", input({})));
                std::printf("run_program, a default changed:\n%s\nand again:\n%s\n", first.c_str(), second.c_str());
                const std::string count = pg::product::kIsInstrument ? "(2)" : "(1)";
                P.eq("run.dials_listed_when_declared_anew", has(first, "Its dials:\n1 ") && !has(first, "Its dials: unchanged") ? 1 : 0, 1);
                P.eq("run.dials_then_one_line", has(second, "Its dials: unchanged " + count + ".\n") && !has(second, "Its dials:\n") ? 1 : 0, 1);
                // FMinus's warnings: the program plays, and run_program says them on one line (clang's note left out).
                pg::Draft warned = was;
                warned.files[0].text += "enum Wave { SAW, SQUARE, NOISE };\nfloat wave(enum Wave w)\n{\n    switch (w)\n    {\n"
                                        "        case SAW: return 1;\n    }\n    return 0;\n}\n";
                sp.editorPort().setDraft(warned);
                const pg::ChatAgent::McpResult w = sa.mcpCall("run_program", input({}));
                const std::string told = allText(w);
                std::printf("run_program, a switch missing two values:\n%s\n", told.c_str());
                const std::size_t line = told.find("Warning (it compiles and plays as written): program.fm:");   // one warning
                const std::size_t lineEnd = line == std::string::npos ? line : told.find('\n', line);
                const std::string one = line == std::string::npos ? std::string() : told.substr(line, lineEnd - line);
                P.eq("run.warnings_one_line", !w.isError && has(told, "Compiled in") && has(one, "enumeration values 'SQUARE' and 'NOISE' not "
                                                                                                  "handled in switch [-Wswitch]")
                                                  && !has(told, "add missing switch cases") && !has(told, "Notes:") ? 1 : 0, 1);
                sp.editorPort().setDraft(was);
                sp.editorPort().run(was.files);
                sp.settle();
            }

            // Checks that cannot pass: the turn goes on twice, then ends.
            juce::Array<juce::var> impossible;
            impossible.add(input({ { "label", "Impossibly loud" }, { "metric", pg::product::kIsInstrument ? "rms_db" : "sine_rms_db" },
                                   { "min", 30.0 } }));
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_c4", "set_checks", input({ { "checks", impossible } })).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Done.").end()));
            ss->add(fake::Response::ok(fake::Sse().start().text("Still done.").end()));
            ss->add(fake::Response::ok(fake::Sse().start().text("It cannot pass: +30 dBFS is beyond the output.").end()));
            const int b2 = turn("louder", 4);
            P.eq("checks.limit_posts", ss->postCount() - b2, 4);
            P.eq("checks.limit_last_says", says(lastUser(b2 + 3), "will not ask again") ? 1 : 0, 1);
            P.eq("checks.limit_first_says_once_more", says(lastUser(b2 + 2), "asks once more")
                                                          && !says(lastUser(b2 + 2), "Your turn ends") ? 1 : 0, 1);
            P.eq("checks.limit_answer", lastText(sa.chatState(), pg::ChatEntry::Kind::assistant)
                                            == "It cannot pass: +30 dBFS is beyond the output." ? 1 : 0, 1);

            // A check that cannot be: refused, nothing set.
            juce::Array<juce::var> bad;
            bad.add(input({ { "label", "Loudness" }, { "metric", "loudness" }, { "max", 1.0 } }));
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_c5", "set_checks", input({ { "checks", bad } })).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Oops.").end()));
            const int b3 = turn("check loudness", 2);
            const juce::Array<juce::var> r3 = arr(lastUser(b3 + 1).getProperty("content", {}));
            P.eq("checks.bad_refused", !r3.isEmpty() && static_cast<bool>(r3[0].getProperty("is_error", false))
                                           && has(resultText(b3 + 1), "no metric 'loudness'") ? 1 : 0, 1);

            // A turn that only talks is never sent on, though a check fails.
            ss->add(fake::Response::ok(fake::Sse().start().text("The level is set by the first dial.").end()));
            const int bq = turn("what does the first dial do?", 1);
            P.eq("checks.talk_no_nudge", ss->postCount() - bq, 1);
            // Nor is one that only lists them (set_checks without checks), though one fails.
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_c6", "set_checks", input({})).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("That is the one check.").end()));
            const int bl = turn("which checks are set?", 2);
            P.eq("checks.list_no_nudge", ss->postCount() - bl == 2 && has(resultText(bl + 1), "1 check is set") ? 1 : 0, 1);
            // Nor is one that only sweeps a dial (tune_dials' sweep sets nothing), though one fails.
            juce::var sweepIn = input({ { "tune", juce::Array<juce::var>{ juce::var(fixDial) } },
                                        { "sweep", pg::product::kIsInstrument ? juce::Array<juce::var>{ 0.1, 0.3 } : juce::Array<juce::var>{ -8.0, -4.0 } },
                                        { "goals", juce::Array<juce::var>{ input({ { "metric", pg::product::kIsInstrument ? "rms_db" : "sine_gain_db" } }) } } });
            if constexpr (pg::product::kIsInstrument)
                sweepIn.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_c7", "tune_dials", sweepIn).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("The level follows it.").end()));
            const int bw = turn("how does that dial change the level?", 2);
            P.eq("checks.sweep_no_nudge", ss->postCount() - bw == 2 && has(resultText(bw + 1), "No dial was set") ? 1 : 0, 1);
            // Nor is one that only exports the files (write_file's to changes nothing in the plugin), though one fails.
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_c8", "write_file", input({ { "to", "backup" } })).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("The files are saved.").end()));
            const int bx = turn("save a copy of the files", 2);
            P.eq("checks.export_no_nudge", ss->postCount() - bx == 2 && has(resultText(bx + 1), "It changed nothing in the plugin") ? 1 : 0, 1);

            // The session keeps the checks; Clear forgets them.
            const std::string saved = sa.saveState();
            P.eq("checks.session", has(saved, "\"checks\"") && has(saved, "Impossibly loud") ? 1 : 0, 1);
            sa.loadState(saved);
            P.eq("checks.session_loads", sa.chatState().checks ? 1 : 0, 1);
            sa.clearChecks();
            P.eq("checks.cleared", sa.chatState().checks ? 0 : 1, 1);
            P.eq("checks.cleared_note", lastText(sa.chatState(), pg::ChatEntry::Kind::note) == "The checks are cleared: the plugin no longer measures them." ? 1 : 0, 1);
            ss->add(fake::Response::ok(fake::Sse().start().text("Done.").end()));
            const int b4 = turn("thanks", 1);
            P.eq("checks.cleared_no_nudge", ss->postCount() - b4, 1);

            // Cleared while they are measured: no card, nothing for Claude, and the turn is not sent on.
            const auto cardsShown = [&] {
                const std::vector<pg::ChatEntry> es = sa.chatState().entries;
                return std::count_if(es.begin(), es.end(), [](const pg::ChatEntry& e) { return e.kind == pg::ChatEntry::Kind::checks; });
            };
            const auto cardsBefore = cardsShown();
            sa.setChecksHookForTests([&] { sa.clearChecks(); });
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_c9", "set_checks", input({ { "checks", impossible } })).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Done.").end()));
            const int b5 = turn("louder again", 2);
            P.eq("checks.cleared_while_measured", ss->postCount() - b5 == 2 && !sa.chatState().checks && cardsShown() == cardsBefore
                                                      && has(resultText(b5 + 1), "Set 1 check") && !has(resultText(b5 + 1), "Checks: ") ? 1 : 0, 1);
            // A new chat while a call of Claude Desktop's measures them: the new chat gets no card of them.
            sa.setChecksHookForTests([&] { std::thread([&] { sa.newChat(); }).join(); });
            sa.mcpCall("set_checks", input({ { "checks", impossible } }));
            sa.setChecksHookForTests(nullptr);
            sa.waitIdle();
            P.eq("checks.new_chat_no_card", cardsShown() == 0 && !sa.chatState().checks ? 1 : 0, 1);
        }

        // ---- CHECKS' DIALS: a failing check names the dials it took; dials_from ---------------------------------------------
        {
            const pg::Control k = sp.control(dialSlot);
            const float was = pg::plainOf(k, sp.getParameters()[dialSlot]->getValue());
            const auto setDial = [&](float plain) {                  // the user's move (as the host's: no gesture)
                sp.getParameters()[dialSlot]->setValueNotifyingHost(pg::normOf(k, plain));
                sp.poll();
            };
            const float up = pg::product::kIsInstrument ? 0.0f : 12.0f;
            juce::var quiet = input({ { "label", "Not too loud" }, { "metric", pg::product::kIsInstrument ? "rms_db" : "sine_gain_db" },
                                      { "max", pg::product::kIsInstrument ? -10.0 : 3.0 } });
            if constexpr (pg::product::kIsInstrument)
                quiet.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
            const juce::Array<juce::var> list{ quiet };
            const auto cardText = [&] {
                const pg::ChatState st = sa.chatState();
                for (auto it = st.entries.rbegin(); it != st.entries.rend(); ++it)
                    if (it->kind == pg::ChatEntry::Kind::checks && !it->checks.empty())
                        return it->checks[0].detail;
                return std::string();
            };
            // From the plugin's dials as they are (the default): it passes at the defaults, and fails, naming the dial, once
            // the user turns it up.
            setDial(k.def);
            const std::string set = allText(sa.mcpCall("set_checks", input({ { "checks", juce::var(list) } })));
            setDial(up);
            const std::string moved = allText(sa.mcpCall("run_program", input({})));
            std::printf("set_checks at the defaults:\n%s\nrun_program after the user turned %s up:\n%s\n", set.c_str(), levelDial, moved.c_str());
            P.eq("checkdials.passes_at_defaults", has(set, "Checks: 1 of 1 pass.") ? 1 : 0, 1);
            P.eq("checkdials.fail_names_the_dial", has(moved, "Checks: 0 of 1 pass.\n- FAIL Not too loud (")
                                                       && has(moved, "; it takes the dials as they are now, these off their defaults: "
                                                                         + std::string(levelDial) + " ") ? 1 : 0, 1);
            // From a snapshot: the dials as they were when set, whatever the user does after; kept by the session.
            setDial(k.def);
            const std::string shot = allText(sa.mcpCall("set_checks", input({ { "checks", juce::var(list) }, { "dials_from", "snapshot" } })));
            setDial(up);
            const std::string kept = allText(sa.mcpCall("run_program", input({})));
            P.eq("checkdials.snapshot", has(shot, "Set 1 check, the dials they do not name as they are now.") && has(shot, "Checks: 1 of 1 pass.")
                                            && has(kept, "Checks: 1 of 1 pass.") && has(cardText(), "dials as set") ? 1 : 0, 1);
            const std::string saved = sa.saveState();
            const juce::var savedCheck = arr(claude::parseJson(saved).getProperty("checks", {}))[0];
            P.eq("checkdials.snapshot_saved", str(savedCheck, "dials_from") == "snapshot"
                                                  && std::fabs(static_cast<double>(savedCheck["snapshot"][levelDial]) - k.def) < 1e-4 ? 1 : 0, 1);
            sa.loadState(saved);
            const std::string loaded = allText(sa.mcpCall("run_program", input({})));
            P.eq("checkdials.snapshot_loads", has(loaded, "Checks: 1 of 1 pass.") ? 1 : 0, 1);
            // From the defaults, the user's move aside; a word dials_from does not take is refused.
            const std::string defaults = allText(sa.mcpCall("set_checks", input({ { "checks", juce::var(list) }, { "dials_from", "defaults" } })));
            P.eq("checkdials.defaults", has(defaults, "the dials they do not name at their defaults") && has(defaults, "Checks: 1 of 1 pass.") ? 1 : 0, 1);
            const pg::ChatAgent::McpResult bad = sa.mcpCall("set_checks", input({ { "checks", juce::var(list) }, { "dials_from", "sometimes" } }));
            P.eq("checkdials.bad_refused", bad.isError && has(allText(bad), "dials_from is current, snapshot or defaults") ? 1 : 0, 1);
            // A check at the defaults that fails, the user's dial turned up: its line says the dials as they are do not
            // affect it, and names no dial as moved.
            {
                juce::var never = input({ { "label", "Never this loud" }, { "metric", pg::product::kIsInstrument ? "rms_db" : "sine_gain_db" },
                                          { "min", 30.0 } });
                if constexpr (pg::product::kIsInstrument)
                    never.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                setDial(up);
                const std::string fails = allText(sa.mcpCall("set_checks", input({ { "checks", juce::Array<juce::var>{ never } },
                                                                                    { "dials_from", "defaults" } })));
                std::printf("set_checks at the defaults, failing, %s turned up:\n%s\n", levelDial, fails.c_str());
                P.eq("checkdials.defaults_fail_words", has(fails, "- FAIL Never this loud (") && has(fails, "; dials at defaults): ")
                                                           && has(fails, "; the dials as they are now do not affect it\n")
                                                           && !has(fails, "moved now") && !has(fails, std::string(levelDial) + " ") ? 1 : 0, 1);
                setDial(k.def);
            }
            // A failing check that takes the dials at their defaults: the turn goes on with words that do not say it
            // was measured on the dials as they are now.
            juce::Array<juce::var> loud;
            loud.add(input({ { "label", "Impossibly loud" }, { "metric", pg::product::kIsInstrument ? "rms_db" : "sine_rms_db" }, { "min", 30.0 } }));
            ss->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_d1", "set_checks", input({ { "checks", loud }, { "dials_from", "defaults" } }))
                                           .end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Done.").end()));
            ss->add(fake::Response::ok(fake::Sse().start().text("Still done.").end()));
            ss->add(fake::Response::ok(fake::Sse().start().text("It cannot pass.").end()));
            const int bn = turn("as loud as it goes", 4);
            const juce::var nudge = lastUser(bn + 2);
            P.eq("checkdials.nudge_words", says(nudge, "(From the plugin: your checks, measured on the files as they are now, each with the dials it takes.\n")
                                               && says(nudge, "dials at defaults") ? 1 : 0, 1);
            sa.clearChecks();

            // The one-shot renders' dials_from: measure_output, view_sound and trace take the dials they do not name as
            // the user has them (the default), or at the program's defaults, the user's move aside and the first line
            // saying so; a word they do not take (a check's snapshot) refused.
            setDial(up);
            const std::string upDials = pg::product::kIsInstrument ? "Dials: level 0, " : "Dials: gain 12.\n";   // the release as set before
            const std::string defDials = pg::product::kIsInstrument ? "level -20, release 0.5" : "gain 0";
            const std::string said = "The dials not named are at their defaults.\n";
            juce::var short_ = input({ { "hold_seconds", 0.3 }, { "tail_seconds", 0.2 } });
            if constexpr (pg::product::kIsInstrument)
                short_.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
            const std::string asNow = toolText(sa.mcpCall("measure_output", short_));
            short_.getDynamicObject()->setProperty("dials_from", "defaults");
            const std::string atDefaults = toolText(sa.mcpCall("measure_output", short_));
            const pg::ChatAgent::McpResult seen = sa.mcpCall("view_sound", short_);
            const std::string looked = toolText(seen);
            const std::string traced = toolText(sa.mcpCall("trace", short_));
            short_.getDynamicObject()->setProperty("dials_from", "snapshot");
            const pg::ChatAgent::McpResult wrong = sa.mcpCall("measure_output", short_);
            std::printf("measure_output, the user's dials, then dials_from defaults:\n%s\n%s\nview_sound: %s\ntrace: %s\n", asNow.c_str(),
                        atDefaults.c_str(), looked.c_str(), traced.c_str());
            P.eq("renderdials.current", has(asNow, upDials) && !has(asNow, said) ? 1 : 0, 1);
            P.eq("renderdials.defaults", atDefaults.rfind(said, 0) == 0 && has(atDefaults, "Dials: " + defDials + ".\n") ? 1 : 0, 1);
            P.eq("renderdials.view_sound", has(looked, said) && has(looked, "Dials: " + defDials + ".") ? 1 : 0, 1);
            P.eq("renderdials.trace", traced.rfind(said, 0) == 0 && has(traced, "; dials " + defDials + ";") ? 1 : 0, 1);
            P.eq("renderdials.bad_refused", wrong.isError && has(allText(wrong), "dials_from is current") ? 1 : 0, 1);
            // compare's own dials: own (the default) lays B's level over the user's dials, the same as A's; defaults puts
            // the dials no side sets at the program's defaults (A, the editor's files, at the default level against B's
            // own), the first line saying so; a word it does not take refused.
            const juce::var givenUp = input({ { "dials", input({ { levelDial, static_cast<double>(up) } }) } });
            const std::string cmpOwn = toolText(sa.mcpCall("compare", input({ { "a", "editor" }, { "b", givenUp } })));
            const std::string cmpDefaults = toolText(sa.mcpCall("compare", input({ { "a", "editor" }, { "b", givenUp }, { "dials", "defaults" } })));
            const pg::ChatAgent::McpResult cmpWrong = sa.mcpCall("compare", input({ { "a", "editor" }, { "b", "editor" }, { "dials", "snapshot" } }));
            std::printf("compare, own dials:\n%s\ncompare, dials defaults:\n%s\n", cmpOwn.c_str(), cmpDefaults.c_str());
            P.eq("renderdials.compare_own", has(cmpOwn, "; the same dials.") && !has(cmpOwn, said) ? 1 : 0, 1);
            P.eq("renderdials.compare_defaults", cmpDefaults.rfind(said, 0) == 0 && has(cmpDefaults, "; dials " + std::string(levelDial) + " ")
                                                     && !has(cmpDefaults, "Identical bits") ? 1 : 0, 1);
            P.eq("renderdials.compare_bad_refused", cmpWrong.isError && has(allText(cmpWrong), "dials is own") ? 1 : 0, 1);
            // view_sound's picture through MCP, made to fit a tool's result from a JPEG's own bytes: most of its width
            // (sized from the PNG's bytes, it was 391 px of 1120).
            {
                int width = 0, height = 0;
                std::string type;
                for (const juce::var& b : arr(seen.content))
                    if (str(b, "type") == "image")
                    {
                        juce::MemoryOutputStream bytes;
                        juce::Base64::convertFromBase64(bytes, juce::String(str(b, "data")));
                        const juce::Image img = juce::ImageFileFormat::loadFrom(bytes.getData(), bytes.getDataSize());
                        width = img.getWidth();
                        height = img.getHeight();
                        type = str(b, "mimeType");
                        juce::File(juce::String(probe::outPath("plugin.chat.view_sound.mcp.jpg"))).replaceWithData(bytes.getData(), bytes.getDataSize());
                    }
                std::printf("view_sound through MCP: %s of %d x %d\n", type.c_str(), width, height);
                P.ge("renderdials.mcp_picture_width", static_cast<double>(width), 800.0);
            }

            // ---- WINDOW ----------------------------------------------------------------------------------------------------
            {
                const auto withWindow = [&](const juce::var& window) {
                    juce::var in = input({ { "hold_seconds", 0.3 }, { "tail_seconds", 0.2 }, { "window", window } });
                    if constexpr (pg::product::kIsInstrument)
                        in.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                    return in;
                };
                const juce::var window = input({ { "from", 0.1 }, { "to", 0.25 } });
                const std::string over = toolText(sa.mcpCall("measure_output", withWindow(window)));
                std::printf("measure_output with a window:\n%s\n", over.c_str());
                P.eq("window.measure", has(over, "Window: 0.10 to 0.25 s of ")
                                           && has(over, pg::product::kIsInstrument ? "In the window: peak " : "for 0.30 s, in the window: out peak ")
                                           ? 1 : 0, 1);
                int refused = 0;
                const juce::var unfit[] = { input({ { "from", 0.3 }, { "to", 0.2 } }), input({ { "from", -1.0 }, { "to", 1.0 } }),
                                          input({ { "from", 0.0 }, { "to", 320.0 } }), input({ { "to", 1.0 } }),
                                          input({ { "from", 0.0 }, { "to", 1.0 }, { "at", 2.0 } }), juce::var("all"),
                                          input({ { "from", 0.5 }, { "to", 0.505 } }) };
                for (const juce::var& b : unfit)
                {
                    const pg::ChatAgent::McpResult r = sa.mcpCall("measure_output", withWindow(b));
                    refused += r.isError && has(allText(r), "window: {from, to}, seconds of the render, 0 <= from < to <= 310, at "
                                                            "least 0.01 s long") ? 1 : 0;
                }
                P.eq("window.bad_refused", refused, static_cast<int64_t>(std::size(unfit)));
                // A picture's window ends by 20 s (its render's 10 s and the tail), the numbers' by 310 s.
                const pg::ChatAgent::McpResult pictured = sa.mcpCall("view_sound", withWindow(input({ { "from", 0.0 }, { "to", 30.0 } })));
                P.eq("window.picture_cap", pictured.isError && has(allText(pictured), "0 <= from < to <= 20, at least 0.01 s long")
                                               && !sa.mcpCall("measure_output", withWindow(input({ { "from", 0.0 }, { "to", 0.25 } }))).isError
                                               ? 1 : 0, 1);
                // The least window, 0.03 - 0.02 rounding under 0.01, is taken.
                P.eq("window.least_taken", !sa.mcpCall("measure_output", withWindow(input({ { "from", 0.02 }, { "to", 0.03 } }))).isError
                                               ? 1 : 0, 1);
                // trace and compare take none: they say so (trace's render would go on to the window's end).
                const pg::ChatAgent::McpResult windowTrace = sa.mcpCall("trace", input({ { "window", window } }));
                const pg::ChatAgent::McpResult windowCompare =
                    sa.mcpCall("compare", input({ { "a", "editor" }, { "b", "editor" }, { "window", window } }));
                P.eq("window.trace_compare_refuse", windowTrace.isError && has(allText(windowTrace), "trace takes no window")
                                                        && windowCompare.isError && has(allText(windowCompare), "compare takes no window")
                                                        ? 1 : 0, 1);
                // A check keeps its window: its line and the card name it, the session saves it and loads it back.
                juce::var check = withWindow(window);
                check.getDynamicObject()->setProperty("label", "Level over the window");
                check.getDynamicObject()->setProperty("metric", pg::product::kIsInstrument ? "rms_db" : "sine_gain_db");
                check.getDynamicObject()->setProperty("max", -100.0);
                const std::string failing = allText(sa.mcpCall("set_checks", input({ { "checks", juce::Array<juce::var>{ check } } })));
                std::printf("set_checks with a window:\n%s\n", failing.c_str());
                P.eq("window.check_line", has(failing, std::string("- FAIL Level over the window (")
                                                           + (pg::product::kIsInstrument ? "rms_db" : "sine_gain_db") + "; 0.10 to 0.25 s): ")
                                              ? 1 : 0, 1);
                check.getDynamicObject()->setProperty("max", 100.0);
                const std::string passing = allText(sa.mcpCall("set_checks", input({ { "checks", juce::Array<juce::var>{ check } } })));
                std::string card;
                for (const pg::ChatEntry& e : sa.chatState().entries)
                    if (e.kind == pg::ChatEntry::Kind::checks && !e.checks.empty())
                        card = e.checks[0].detail;
                const std::string keptState = sa.saveState();
                const juce::var windowCheck = arr(claude::parseJson(keptState).getProperty("checks", {}))[0];
                P.eq("window.check_saved", has(passing, "Checks: 1 of 1 pass.") && has(card, "0.10 to 0.25 s")
                                               && std::fabs(static_cast<double>(windowCheck["window"]["from"]) - 0.1) < 1e-9
                                               && std::fabs(static_cast<double>(windowCheck["window"]["to"]) - 0.25) < 1e-9 ? 1 : 0, 1);
                sa.loadState(keptState);
                P.eq("window.check_loads", sa.saveState() == keptState && has(allText(sa.mcpCall("run_program", input({}))), "Checks: 1 of 1 pass.")
                                               ? 1 : 0, 1);
                sa.clearChecks();
                // tune_dials measures its goals over the window too (it takes the render settings).
                juce::var tune = withWindow(window);
                tune.getDynamicObject()->setProperty("tune", juce::Array<juce::var>{ juce::var(levelDial) });
                tune.getDynamicObject()->setProperty(
                    "goals", juce::Array<juce::var>{ input({ { "metric", pg::product::kIsInstrument ? "rms_db" : "sine_gain_db" },
                                                             { "max", 100.0 } }) });
                tune.getDynamicObject()->setProperty("apply", false);
                const pg::ChatAgent::McpResult tuned = sa.mcpCall("tune_dials", tune);
                P.eq("window.tune_takes_it", !tuned.isError && has(allText(tuned), "Every goal is met already") ? 1 : 0, 1);
            }

            // ---- LONG: a render that returns numbers lasts up to 300 s, a picture's 10; a cancel stops one as it goes ----
            {
                using Clock = std::chrono::steady_clock;
                const auto held = [&](double hold) {
                    juce::var in = input({ { "hold_seconds", hold }, { "tail_seconds", 0.2 } });
                    if constexpr (pg::product::kIsInstrument)
                        in.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                    return in;
                };
                const auto with = [](juce::var in, const char* key, const juce::var& v) {
                    in.getDynamicObject()->setProperty(key, v);
                    return in;
                };
                // A metric's value from the report's last line ("Metrics: ... rms_db=-17.2 ...").
                const auto metric = [](const std::string& t, const std::string& name) {
                    const std::size_t at = t.find(" " + name + "=");
                    return at == std::string::npos ? std::nan("") : std::atof(t.c_str() + at + name.size() + 2);
                };
                const char* const level = pg::product::kIsInstrument ? "rms_db" : "sine_gain_db";
                const auto t0 = Clock::now();
                const pg::ChatAgent::McpResult longer = sa.mcpCall("measure_output", held(300.0));
                const double took = std::chrono::duration<double>(Clock::now() - t0).count();
                const std::string text = allText(longer), plain = allText(sa.mcpCall("measure_output", held(1.0)));
                std::printf("measure_output, held 300 s, in %.1f s:\n%s\n", took, text.c_str());
                P.eq("long.measure_300s", !longer.isError && has(text, pg::product::kIsInstrument ? "held 300.00 s, then released" : "for 300.00 s")
                                              && has(text, "Metrics: ") && !has(text, "Cancelled") ? 1 : 0, 1);
                P.near("long.level_as_1s", metric(text, level), metric(plain, level), 0.15);
                P.le("long.measure_300s_seconds", took, 120.0);
                // Past the caps, refused in words that name them.
                const auto refused = [&](const char* tool, const juce::var& in, const std::string& words) {
                    const pg::ChatAgent::McpResult r = sa.mcpCall(tool, in);
                    if (!(r.isError && has(allText(r), words)))
                        std::printf("%s, expected refused with \"%s\": %s\n", tool, words.c_str(), allText(r).c_str());
                    return r.isError && has(allText(r), words) ? 1 : 0;
                };
                const juce::var late = input({ { "automate", juce::Array<juce::var>{ input({ { "dial", levelDial }, { "at", 301.0 }, { "to", -6.0 } }) } } });
                const juce::var pastPicture = input({ { "automate", juce::Array<juce::var>{ input({ { "dial", levelDial }, { "at", 11.0 }, { "to", -6.0 } }) } } });
                P.eq("long.hold_refused", refused("measure_output", held(301.0), "hold_seconds is at most 300 s (a render that returns numbers)"), 1);
                P.eq("long.picture_hold_refused",
                     refused("view_sound", held(11.0), "hold_seconds is at most 10 s (a picture's render: measure_output, a check, tune_dials, "
                                                       "trace and compare without its picture take up to 300 s)"), 1);
                P.eq("long.tail_refused", refused("measure_output", with(held(1.0), "tail_seconds", 11.0), "tail_seconds is at most 10 s"), 1);
                P.eq("long.scenario_refused", refused("tune_dials", with(with(held(1.0), "scenario", late), "tune", juce::Array<juce::var>{ juce::var(levelDial) }),
                                                      "scenario.automate[0]: at is 0 to 300 s (a render that returns numbers)"), 1);
                P.eq("long.compare_picture_refused",
                     refused("compare", input({ { "a", "editor" }, { "b", "editor" }, { "picture", true }, { "scenario", pastPicture } }),
                             "scenario.automate[0]: at is 0 to 10 s (a picture's render: "), 1);
                P.eq("long.trace_takes_300", refused("trace", held(301.0), "hold_seconds is at most 300 s"), 1);
                // At 192 kHz the times end by 145 s (a render holds 155 s there with its tail), refused past it, never cut.
                const char* const highTimes = "At 192000 Hz a render's times (hold_seconds, the scenario's) end by 145 s, so that it "
                                              "holds 155 s with the tail (300 s and 310 s up to 96000 Hz); this one's last is at ";
                const juce::var high = input({ { "rate", 192000 } });
                P.eq("long.rate_refused", refused("measure_output", with(held(200.0), "scenario", high),
                                                  std::string(highTimes) + "200 s: render it shorter, or at a lower rate."), 1);
                P.eq("long.rate_gap_refused", refused("measure_output", with(held(150.0), "scenario", high),
                                                      std::string(highTimes) + "150 s: render it shorter, or at a lower rate."), 1);
                P.eq("long.rate_window_refused",
                     refused("measure_output", with(with(held(1.0), "scenario", high), "window", input({ { "from", 0.0 }, { "to", 160.0 } })),
                             "The render would last 160 s at 192000 Hz, past the 155 s a render holds at that rate (310 s up to "
                             "96000 Hz): render it shorter, or at a lower rate."), 1);
                const juce::var at150 = input({ { "automate", juce::Array<juce::var>{ input({ { "dial", levelDial }, { "at", 150.0 }, { "to", -6.0 } }) } } });
                P.eq("long.b_rate_refused", refused("compare", input({ { "a", "editor" }, { "b", "editor" }, { "b_rate", 192000 }, { "scenario", at150 } }),
                                                    "B at b_rate: " + std::string(highTimes) + "150 s: render it shorter, or at a lower rate."), 1);
                // What lasts ends by the cap too: a glide whose at + over passes it, and a note whose at + len does, are
                // refused naming them, never cut there; one that ends at the cap is taken, described with its own times.
                const auto glide = [&](double at, double over) {
                    return input({ { "automate", juce::Array<juce::var>{ input({ { "dial", levelDial }, { "at", at }, { "to", -6.0 }, { "over", over } }) } } });
                };
                P.eq("long.picture_glide_end_refused",
                     refused("view_sound", with(held(1.0), "scenario", glide(9.5, 5.0)),
                             "scenario.automate[0]: at + over is 0 to 10 s (this move ends at 14.5 s) (a picture's render: "), 1);
                P.eq("long.glide_end_refused", refused("measure_output", with(held(1.0), "scenario", glide(295.0, 20.0)),
                                                       "scenario.automate[0]: at + over is 0 to 300 s (this move ends at 315 s) (a render "
                                                       "that returns numbers)"), 1);
                P.eq("long.glide_at_cap_taken", sa.mcpCall("view_sound", with(held(1.0), "scenario", glide(9.0, 1.0))).isError ? 0 : 1, 1);
                if constexpr (pg::product::kIsInstrument)
                {
                    const auto note = [&](double at, double len) {
                        return input({ { "phrase", juce::Array<juce::var>{ input({ { "note", 57 }, { "at", at }, { "len", len } }) } } });
                    };
                    P.eq("long.picture_note_end_refused", refused("view_sound", input({ { "scenario", note(9.0, 5.0) } }),
                                                                  "scenario.phrase[0]: at + len is 0 to 10 s (this note ends at 14 s) "
                                                                  "(a picture's render: "), 1);
                    const pg::ChatAgent::McpResult atCap = sa.mcpCall("view_sound", input({ { "scenario", note(8.0, 2.0) } }));
                    P.eq("long.note_at_cap_taken", !atCap.isError && has(allText(atCap), "a phrase of 1 note (A3) over 10.00 s") ? 1 : 0, 1);
                }
                // Cancelled mid-render (Claude Desktop's cancel): what it reached, at once; the activity said how far.
                pg::ChatAgent::McpResult cut;
                std::atomic<bool> finished{ false };
                std::thread desktop([&] {
                    cut = sa.mcpCall("measure_output", held(300.0), 4242);
                    finished.store(true);
                });
                std::string progress;
                for (int tick = 0; tick < 20000 && progress.empty() && !finished.load(); ++tick)
                {
                    if (const std::string a = sa.chatState().activity; a.rfind("Measuring the sound: ", 0) == 0)
                        progress = a;
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                const auto asked = Clock::now();
                sa.mcpCancel(4242);
                desktop.join();
                const double back = std::chrono::duration<double>(Clock::now() - asked).count();
                const std::string cutText = allText(cut);
                std::printf("measure_output cancelled at \"%s\", back in %.3f s:\n%s\n", progress.c_str(), back, cutText.c_str());
                P.eq("long.cancel_mid_render", !progress.empty() && has(progress, " of 300 s") && has(cutText, "Cancelled ")
                                                   && has(cutText, pg::product::kIsInstrument ? " into the render of the note held (300.20 s long), "
                                                                                              : " into the sine's render (300.00 s long), ")
                                                   && has(cutText, "Nothing was measured.") && !has(cutText, "Metrics:") ? 1 : 0, 1);
                P.le("long.cancel_at_once", back, 2.0);
                const pg::ChatAgent::McpResult next = sa.mcpCall("measure_output", held(1.0));
                P.eq("long.cancel_then_free", !next.isError && has(allText(next), "Metrics: ") && !has(allText(next), "Cancelled") ? 1 : 0, 1);
                // view_sound's render is cancelled as the others are: a cancel that came before the call starts it
                // cancelled, so it draws nothing and says so.
                sa.mcpCancel(4545);
                const pg::ChatAgent::McpResult drawn = sa.mcpCall("view_sound", held(2.0), 4545);
                std::printf("view_sound cancelled before it began:\n%s\n", allText(drawn).c_str());
                P.eq("long.view_sound_cancelled", drawn.isError && has(allText(drawn), "Cancelled ") && has(allText(drawn), "nothing was drawn")
                                                      ? 1 : 0, 1);
                P.eq("long.view_sound_then_free", sa.mcpCall("view_sound", held(1.0)).isError ? 0 : 1, 1);

                // MISTYPED: a render setting of the wrong JSON type is refused in words, never dropped; compare refuses
                // the render settings it does not take; view_sound's close-up takes both its ends or neither.
                P.eq("mistyped.hold", refused("measure_output", with(held(1.0), "hold_seconds", "5"), "hold_seconds is a number of seconds"), 1);
                P.eq("mistyped.velocity", refused("measure_output", with(held(1.0), "velocity", "loud"), "velocity is a number"), 1);
                P.eq("mistyped.dial", refused("measure_output", with(held(1.0), "dials", input({ { levelDial, "2000" } })),
                                              std::string("dials.") + levelDial + " is a number"), 1);
                P.eq("mistyped.dials_object", refused("measure_output", with(held(1.0), "dials", "loud"), "dials is an object"), 1);
                P.eq("mistyped.notes", refused("measure_output", with(held(1.0), "notes", "57"), "notes is a list of MIDI notes"), 1);
                P.eq("mistyped.check_index",
                     refused("set_checks", input({ { "mode", "merge" },
                                                   { "checks", juce::Array<juce::var>{ input({ { "index", "2" }, { "label", "Level" },
                                                                                               { "metric", level }, { "max", 0.0 } }) } } }),
                             "index is a whole number"), 1);
                P.eq("mistyped.compare_hold", refused("compare", input({ { "a", "editor" }, { "b", "editor" }, { "hold_seconds", 1.0 } }),
                                                      "compare takes no hold_seconds"), 1);
                P.eq("closeup.from_alone", refused("view_sound", with(held(1.0), "from_seconds", 0.5), "from_seconds and to_seconds go together"), 1);
                P.eq("closeup.backwards", refused("view_sound", with(with(held(1.0), "from_seconds", 0.5), "to_seconds", 0.4),
                                                  "to_seconds is after from_seconds"), 1);
                P.eq("closeup.both_taken", sa.mcpCall("view_sound", with(with(held(1.0), "from_seconds", 0.5), "to_seconds", 0.52)).isError ? 0 : 1, 1);
            }

            // ---- SPECTRUM ----------------------------------------------------------------------------------------------
            {
                const auto withBands = [&](const juce::var& kind) {
                    juce::var in = input({ { "hold_seconds", 0.5 }, { "tail_seconds", 0.2 }, { "spectrum", kind } });
                    if constexpr (pg::product::kIsInstrument)
                        in.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                    return in;
                };
                const std::string thirds = toolText(sa.mcpCall("measure_output", withBands("third")));
                const std::string notes = toolText(sa.mcpCall("measure_output", withBands("semitone")));
                const std::string octaves = toolText(sa.mcpCall("measure_output", withBands("octave")));
                std::printf("measure_output with spectrum third:\n%s\n", thirds.c_str());
                const std::string of = pg::product::kIsInstrument ? " while held (Hz: dBFS; " : " of the noise, out against in (Hz: gain dB; ";
                // Each line names its frames (the semitones' as long as the held part, 0.45 s) and the band below which a
                // tone spreads over the bands beside it.
                P.eq("spectrum.third", has(thirds, "Third-octave bands" + of + "0.4 s Hann frames; below 25 Hz a tone spreads over the "
                                                   "bands beside it): 20: ") && has(thirds, ", 20k: ") ? 1 : 0, 1);
                P.eq("spectrum.octave", has(octaves, "Octave bands" + of + "0.4 s Hann frames): 31.5: ") && has(octaves, ", 16k: ") ? 1 : 0, 1);
                P.eq("spectrum.semitone", has(notes, "Semitone bands") && has(notes, "a point a MIDI note, an octave a group after its first note")
                                              && has(notes, std::string(pg::product::kIsInstrument ? "(dBFS; " : "(gain dB; ")
                                                                + "0.45 s Hann frames, as long as the part, up to 2 s; below F2 a tone "
                                                                  "spreads over the bands beside it): E0 20.6: ")
                                              && has(notes, "; C4 262: ") ? 1 : 0, 1);
                int widthsRefused = 0;
                for (const juce::var& askedWidth : { juce::var("fifth"), juce::var(3), juce::var("Third") })
                {
                    const pg::ChatAgent::McpResult r = sa.mcpCall("measure_output", withBands(askedWidth));
                    widthsRefused += r.isError && has(allText(r), "spectrum is octave, third or semitone") ? 1 : 0;
                }
                P.eq("spectrum.bad_refused", widthsRefused, 3);
                // Every report ends with the metrics measured, name=value; one without a spectrum has no bands line (the
                // wobble line names bands of its own).
                const std::string plain = toolText(sa.mcpCall("measure_output", input({ { "hold_seconds", 0.5 }, { "tail_seconds", 0.2 } })));
                const std::size_t line = plain.rfind("\nMetrics: ");
                P.eq("spectrum.metrics_line", line != std::string::npos && plain.find('\n', line + 1) == plain.size() - 1
                                                  && has(plain.substr(line), pg::product::kIsInstrument ? " rms_db=" : " sine_gain_db=")
                                                  && !has(plain, "Octave bands") && !has(plain, "Third-octave bands")
                                                  && !has(plain, "Semitone bands") ? 1 : 0, 1);
            }

            // ---- PROFILE ---------------------------------------------------------------------------------------------------
            {
                // The program made heavy on a trial copy (a loop of sinf a call), so that the timed calls take samples.
                juce::Array<juce::var> heavier;
                heavier.add(input({ { "file", "program.fm" },
                                    { "old_text", "const float g = expf(0.115129255f * " },
                                    { "new_text", "float w = 0.0f;\n        for (int k = 0; k < 20000; ++k)\n            w = sinf(w + 0.001f * k);\n"
                                                  "        const float g = (1.0f + 0.0000001f * w) * expf(0.115129255f * " } }));
                juce::var in = input({ { "hold_seconds", 1.0 }, { "tail_seconds", 0.2 }, { "profile", true }, { "try_edits", heavier } });
                const std::string profiled = toolText(sa.mcpCall("measure_output", in));
                const std::size_t at = profiled.find("\nProfile");
                std::printf("measure_output with profile: %s\n",
                            at == std::string::npos ? "(no line)" : profiled.substr(at + 1, profiled.find('\n', at + 1) - at - 1).c_str());
                const std::string processOf = pg::product::kIsInstrument ? "Voice::process " : "Effect::process ";
                P.eq("profile.line", at != std::string::npos && profiled.rfind("With 1 trial edit; nothing in the plugin changed.\n", 0) == 0
                                         && (pg::profile::available() ? has(profiled, " samples of the rendering thread, about every ")
                                                                            && has(profiled, "inlined into it): " + processOf)
                                                                      : has(profiled, "Profile: none (this platform"))
                                         && has(profiled, "\nMetrics: ") ? 1 : 0, 1);
                in.getDynamicObject()->setProperty("profile", "yes");
                const pg::ChatAgent::McpResult notBool = sa.mcpCall("measure_output", in);
                P.eq("profile.bad_refused", notBool.isError && has(allText(notBool), "profile is true or false") ? 1 : 0, 1);
            }

            // ---- BASE ------------------------------------------------------------------------------------------------------
            if constexpr (pg::product::kIsInstrument)
            {
                const auto withBase = [&](const juce::var& base) {
                    juce::var in = input({ { "hold_seconds", 0.5 }, { "tail_seconds", 0.2 }, { "base_hz", base } });
                    in.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                    return in;
                };
                const std::string based = toolText(sa.mcpCall("measure_output", withBase(110.0)));
                std::printf("measure_output with base_hz 110:\n%s\n", based.c_str());
                P.eq("base.measure", has(based, "Off the orders of 110.00 Hz (base_hz) while held, more than ")
                                         && has(based, " off_order_db=") ? 1 : 0, 1);
                int refused = 0;
                for (const juce::var& b : { juce::var(0.5), juce::var(30000.0), juce::var("low") })
                {
                    const pg::ChatAgent::McpResult r = sa.mcpCall("measure_output", withBase(b));
                    refused += r.isError && has(allText(r), "base_hz: the orders' base, 1 to 20000 Hz") ? 1 : 0;
                }
                P.eq("base.bad_refused", refused, 3);
                // A check keeps its base: its line names it, the session saves it and loads it back.
                juce::var check = withBase(110.0);
                check.getDynamicObject()->setProperty("label", "Nothing off the orders");
                check.getDynamicObject()->setProperty("metric", "off_order_db");
                check.getDynamicObject()->setProperty("max", -300.0);
                const std::string failing = allText(sa.mcpCall("set_checks", input({ { "checks", juce::Array<juce::var>{ check } } })));
                P.eq("base.check_line", has(failing, "- FAIL Nothing off the orders (off_order_db; base_hz 110): ") ? 1 : 0, 1);
                check.getDynamicObject()->setProperty("max", 100.0);
                const std::string passing = allText(sa.mcpCall("set_checks", input({ { "checks", juce::Array<juce::var>{ check } } })));
                const std::string keptState = sa.saveState();
                const juce::var baseCheck = arr(claude::parseJson(keptState).getProperty("checks", {}))[0];
                P.eq("base.check_saved", has(passing, "Checks: 1 of 1 pass.") && std::fabs(static_cast<double>(baseCheck["base_hz"]) - 110.0) < 1e-9
                                             ? 1 : 0, 1);
                sa.loadState(keptState);
                P.eq("base.check_loads", sa.saveState() == keptState ? 1 : 0, 1);
                sa.clearChecks();
            }
            setDial(was);
        }

        // ---- CHECKEDIT: the checks read back, changed one at a time, and a dial they name gone ---------------------------------
        {
            const pg::Control k = sp.control(dialSlot);
            const float was = pg::plainOf(k, sp.getParameters()[dialSlot]->getValue());
            sp.getParameters()[dialSlot]->setValueNotifyingHost(pg::normOf(k, k.def));
            sp.poll();
            const char* metric = pg::product::kIsInstrument ? "rms_db" : "sine_gain_db";
            const double most = pg::product::kIsInstrument ? -10.0 : 3.0;
            const auto check = [&](const char* label, double max) {
                juce::var c = input({ { "label", label }, { "metric", metric }, { "max", max } });
                if constexpr (pg::product::kIsInstrument)
                    c.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                return c;
            };
            const auto call = [&](juce::var in) { return sa.mcpCall("set_checks", in); };
            // A listing's numbered line `n` ("2. {...}"), parsed.
            const auto listed = [](const std::string& text, int n) {
                const std::string head = "\n" + std::to_string(n) + ". ";
                const std::size_t at = text.find(head);
                if (at == std::string::npos)
                    return juce::var();
                const std::size_t from = at + head.size();
                return claude::parseJson(text.substr(from, text.find('\n', from) - from));
            };
            sa.clearChecks();
            const pg::ChatAgent::McpResult none = call(input({}));
            P.eq("checkedit.list_none", !none.isError && toolText(none) == "No checks are set." ? 1 : 0, 1);

            // Two checks: one with a dial of its own, one with a scenario that moves it.
            juce::var held = check("Level held", most);
            held.getDynamicObject()->setProperty("dials", input({ { levelDial, static_cast<double>(k.def) } }));
            juce::var moved = check("Level moved", most);
            moved.getDynamicObject()->setProperty(
                "scenario", input({ { "automate", juce::Array<juce::var>{ input({ { "dial", levelDial }, { "at", 0.2 },
                                                                                   { "to", static_cast<double>(k.def) } }) } } }));
            const std::string set = allText(call(input({ { "checks", juce::Array<juce::var>{ held, moved } } })));
            P.eq("checkedit.set", has(set, "Set 2 checks.") && has(set, "Checks: 2 of 2 pass.") ? 1 : 0, 1);
            const std::string list = allText(call(input({})));
            std::printf("set_checks, listed:\n%s\n", list.c_str());
            const juce::var first = listed(list, 1), second = listed(list, 2);
            P.eq("checkedit.list", has(list, "2 checks are set, each as set_checks takes it, numbered as merge and remove take index:\n1. {")
                                       && str(first, "label") == "Level held" && str(first, "metric") == metric
                                       && std::fabs(static_cast<double>(first["max"]) - most) < 1e-9
                                       && std::fabs(static_cast<double>(first["dials"][levelDial]) - k.def) < 1e-6
                                       && str(first, "dials_from") == "current" && first.hasProperty("hold_seconds")
                                       && first.hasProperty("velocity") == pg::product::kIsInstrument
                                       && (!pg::product::kIsInstrument || static_cast<int>(first["notes"][0]) == 57)
                                       && str(second, "label") == "Level moved"
                                       && str(second["scenario"]["automate"][0], "dial") == levelDial ? 1 : 0, 1);
            P.eq("checkedit.list_numbers_tidy", !has(list, "0000000") && !has(list, "9999999")
                                                    && (!pg::product::kIsInstrument || has(list, "\"velocity\":0.8,")) ? 1 : 0, 1);
            // A listed check given back (merge) is the same check: the list reads the same after.
            const std::string again = allText(call(input({ { "checks", juce::Array<juce::var>{ first } }, { "mode", "merge" } })));
            P.eq("checkedit.round_trip", has(again, "Merged: check 1 (\"Level held\") replaced. 2 checks are set;")
                                             && allText(call(input({}))) == list ? 1 : 0, 1);

            // merge: by label (a new bound), a new label added, by index (renamed); dials_from snapshot on the merged.
            const std::string byLabel = allText(call(input({ { "checks", juce::Array<juce::var>{ check("level held", most - 1.0) } },
                                                             { "mode", "merge" } })));
            const std::string after = allText(call(input({})));
            P.eq("checkedit.merge_by_label", has(byLabel, "Merged: check 1 (\"level held\") replaced. 2 checks are set;")
                                                 && std::fabs(static_cast<double>(listed(after, 1)["max"]) - (most - 1.0)) < 1e-9
                                                 && !listed(after, 1).hasProperty("dials")
                                                 && str(listed(after, 2), "label") == "Level moved" ? 1 : 0, 1);
            juce::var renamed = check("Renamed", most);
            renamed.getDynamicObject()->setProperty("index", 2);
            const std::string merged = allText(call(input({ { "checks", juce::Array<juce::var>{ check("Brand new", most), renamed } },
                                                            { "mode", "merge" }, { "dials_from", "snapshot" } })));
            const std::string three = allText(call(input({})));
            std::printf("merge, add and rename by index:\n%s\n", merged.c_str());
            // The check an index replaced under another label is named with both (a stale index shows).
            P.eq("checkedit.merge_add_index", has(merged, "Merged: check 3 (\"Brand new\") added, check 2 (\"Level moved\" -> \"Renamed\") "
                                                          "replaced, the dials they do not name as they are now. 3 checks are set;")
                                                  && has(merged, "Checks: 3 of 3 pass.") && str(listed(three, 2), "label") == "Renamed"
                                                  && str(listed(three, 3), "label") == "Brand new"
                                                  && str(listed(three, 2), "dials_from") == "snapshot"
                                                  && listed(three, 2)["snapshot"].hasProperty(levelDial)
                                                  && str(listed(three, 1), "dials_from") == "current" ? 1 : 0, 1);
            // A listed check from a snapshot, given back after the user moved a dial, keeps its own dials_from and
            // snapshot (not the dials now, not the call's current), and the result says so: the list reads the same.
            sp.getParameters()[dialSlot]->setValueNotifyingHost(pg::normOf(k, pg::product::kIsInstrument ? -30.0f : 6.0f));
            sp.poll();
            const std::string shotBack = allText(call(input({ { "checks", juce::Array<juce::var>{ listed(three, 2) } }, { "mode", "merge" } })));
            P.eq("checkedit.round_trip_snapshot", has(shotBack, "Merged: check 2 (\"Renamed\") replaced, the dials they do not name as "
                                                                "their snapshot gives them. 3 checks are set;")
                                                      && allText(call(input({}))) == three ? 1 : 0, 1);
            sp.getParameters()[dialSlot]->setValueNotifyingHost(pg::normOf(k, k.def));
            sp.poll();
            // An item's own dials_from stands for one the call gives, and the result says how each takes its dials: a
            // listed snapshot check under dials_from defaults keeps its snapshot; a listed current one beside another's
            // snapshot, each its own. The list reads the same.
            const std::string ownShot = allText(call(input({ { "checks", juce::Array<juce::var>{ listed(three, 2) } }, { "mode", "merge" },
                                                             { "dials_from", "defaults" } })));
            P.eq("checkedit.own_dials_from", has(ownShot, "Merged: check 2 (\"Renamed\") replaced, the dials they do not name as their "
                                                          "snapshot gives them (an item's own dials_from stands for the call's). 3 checks are set;")
                                                 && allText(call(input({}))) == three ? 1 : 0, 1);
            const std::string ownMixed = allText(call(input({ { "checks", juce::Array<juce::var>{ listed(three, 1), listed(three, 3) } },
                                                              { "mode", "merge" }, { "dials_from", "defaults" } })));
            std::printf("merge, each check's own dials_from under the call's defaults:\n%s\n", ownMixed.c_str());
            P.eq("checkedit.own_dials_from_mixed", has(ownMixed, "Merged: check 1 (\"level held\") replaced, check 3 (\"Brand new\") replaced, "
                                                                 "the dials they do not name as they are when measured (check 1); as "
                                                                 "their snapshot gives them (check 3) (an item's own dials_from stands "
                                                                 "for the call's). 3 checks are set;")
                                                       && allText(call(input({}))) == three ? 1 : 0, 1);
            // One check merged twice in a call: the last item stands, and the result gives its way alone.
            {
                juce::var atDefaults = claude::parseJson(claude::toJson(listed(three, 2)));
                atDefaults.getDynamicObject()->setProperty("dials_from", "defaults");
                const std::string twice = allText(call(input({ { "checks", juce::Array<juce::var>{ atDefaults, listed(three, 2) } },
                                                               { "mode", "merge" } })));
                P.eq("checkedit.merge_twice", has(twice, "Merged: check 2 (\"Renamed\") replaced, check 2 (\"Renamed\") replaced, the dials "
                                                         "they do not name as their snapshot gives them. 3 checks are set;")
                                                  && !has(twice, "at their defaults") && allText(call(input({}))) == three ? 1 : 0, 1);
            }
            // Refused, nothing changed: an index past the list, a mode it does not take, merge without checks, a label
            // none has.
            const pg::ChatAgent::McpResult past = call(input({ { "checks", juce::Array<juce::var>{ [&] {
                                                                   juce::var c = check("Far", most);
                                                                   c.getDynamicObject()->setProperty("index", 9);
                                                                   return c;
                                                               }() } },
                                                               { "mode", "merge" } }));
            const pg::ChatAgent::McpResult badMode = call(input({ { "checks", juce::Array<juce::var>{ check("X", most) } }, { "mode", "append" } }));
            const pg::ChatAgent::McpResult emptyMerge = call(input({ { "mode", "merge" } }));
            const pg::ChatAgent::McpResult noLabel = call(input({ { "checks", juce::Array<juce::var>{ input({ { "label", "Nobody" } }) } },
                                                                  { "mode", "remove" } }));
            P.eq("checkedit.refused", past.isError && has(allText(past), "Check 1: there is no check 9 (3 are set). Nothing was changed.")
                                          && badMode.isError && has(allText(badMode), "mode is replace, merge or remove")
                                          && emptyMerge.isError && has(allText(emptyMerge), "merge needs checks")
                                          && noLabel.isError && has(allText(noLabel), "no check is labelled \"Nobody\"")
                                          && allText(call(input({}))) == three ? 1 : 0, 1);

            // remove: by label, then by index (its label, case aside, that check's); an index whose check has another
            // label refused, nothing changed (the list moved since it was read); the last one removed clears them.
            const std::string byName = allText(call(input({ { "checks", juce::Array<juce::var>{ input({ { "label", "brand new" } }) } },
                                                            { "mode", "remove" } })));
            P.eq("checkedit.remove_by_label", has(byName, "Removed check 3 (\"Brand new\"). 2 checks left.\nChecks: 2 of 2 pass.")
                                                  && str(listed(allText(call(input({}))), 2), "label") == "Renamed" ? 1 : 0, 1);
            const std::string two = allText(call(input({})));
            const pg::ChatAgent::McpResult stale = call(input({ { "checks", juce::Array<juce::var>{ input({ { "label", "Renamed" }, { "index", 1 } }) } },
                                                                { "mode", "remove" } }));
            P.eq("checkedit.remove_stale_index", stale.isError && has(allText(stale), "Check 1: check 1 is \"level held\", not \"Renamed\" "
                                                                                     "(without checks, set_checks lists them). Nothing was changed.")
                                                     && allText(call(input({}))) == two ? 1 : 0, 1);
            const std::string byIndex = allText(call(input({ { "checks", juce::Array<juce::var>{ input({ { "label", "LEVEL HELD" }, { "index", 1 } }) } },
                                                             { "mode", "remove" } })));
            P.eq("checkedit.remove_by_index", has(byIndex, "Removed check 1 (\"level held\"). 1 check left.")
                                                  && has(allText(call(input({}))), "1 check is set") ? 1 : 0, 1);
            const std::string last = allText(call(input({ { "checks", juce::Array<juce::var>{ input({ { "label", "Renamed" } }) } },
                                                          { "mode", "remove" } })));
            P.eq("checkedit.remove_last", has(last, "Removed check 1 (\"Renamed\"). The checks are cleared") && !sa.chatState().checks ? 1 : 0, 1);
            // Two of one label: merge by it is refused, by index is not.
            call(input({ { "checks", juce::Array<juce::var>{ check("Twin", most), check("Twin", most) } } }));
            const pg::ChatAgent::McpResult twin = call(input({ { "checks", juce::Array<juce::var>{ check("Twin", most - 2.0) } }, { "mode", "merge" } }));
            P.eq("checkedit.twin_refused", twin.isError && has(allText(twin), "2 checks are labelled \"Twin\": give the one meant by its index") ? 1 : 0, 1);

            // A check whose dials name a dial the program has not fails, saying so, whatever its metric gives.
            juce::var ghost = check("Ghost dial", 100.0);
            ghost.getDynamicObject()->setProperty("dials", input({ { "nosuch", 1.0 } }));
            const std::string ghosted = allText(call(input({ { "checks", juce::Array<juce::var>{ ghost } } })));
            std::printf("a check naming a dial the program has not:\n%s\n", ghosted.c_str());
            P.eq("checkedit.unknown_dial_fails", has(ghosted, "Checks: 0 of 1 pass.\n- FAIL Ghost dial (" + std::string(metric)
                                                                  + "): it names a dial 'nosuch' the program does not have: change "
                                                                    "the check or remove it\n") ? 1 : 0, 1);

            // A run whose declarations rename the dial the checks name: it says which checks it left naming it, and
            // each fails for that; a check from a snapshot that holds it is named apart (measured without it, the new
            // name at its default), and does not fail; the program back, they pass again.
            juce::var shot = check("Level shot", most);
            shot.getDynamicObject()->setProperty("dials_from", "snapshot");
            call(input({ { "checks", juce::Array<juce::var>{ held, moved, shot } } }));
            const pg::Draft before = sp.editorPort().draft();
            pg::Draft renamedDial = before;
            const juce::String newName = pg::product::kIsInstrument ? "volume" : "drive";
            renamedDial.files[0].text = juce::String(renamedDial.files[0].text).replace(levelDial, newName).toStdString();
            sp.editorPort().setDraft(renamedDial);
            const std::string orphaned = allText(sa.mcpCall("run_program", input({})));
            std::printf("run_program, the checks' dial renamed:\n%s\n", orphaned.c_str());
            P.eq("checkedit.orphan_warned", has(orphaned, "Checks that name a dial the program no longer has (each fails until "
                                                          "set_checks changes or removes it):\ncheck 1 (\"Level held\"): "
                                                          + std::string(levelDial) + "\ncheck 2 (\"Level moved\"): " + levelDial + "\n")
                                                && has(orphaned, "Checks: 1 of 3 pass.\n- FAIL Level held (")
                                                && has(orphaned, "it names a dial '" + std::string(levelDial) + "' the program does not have") ? 1 : 0, 1);
            P.eq("checkedit.orphan_snapshot", has(orphaned, "Checks from a snapshot that has a dial the program no longer has (measured "
                                                            "without it; set_checks gives one a new snapshot):\ncheck 3 (\"Level shot\"): "
                                                            "its snapshot's " + std::string(levelDial) + " is gone, "
                                                            + newName.toStdString() + " measures at its default\n")
                                                  && !has(orphaned, "- FAIL Level shot") ? 1 : 0, 1);
            sp.editorPort().setDraft(before);
            const std::string back = allText(sa.mcpCall("run_program", input({})));
            P.eq("checkedit.orphan_back", has(back, "Checks: 3 of 3 pass.") && !has(back, "Checks that name a dial")
                                              && !has(back, "Checks from a snapshot") ? 1 : 0, 1);
            sa.clearChecks();
            sp.getParameters()[dialSlot]->setValueNotifyingHost(pg::normOf(k, was));
            sp.poll();
        }

        // ---- TUNE ----------------------------------------------------------------------------------------------------------
        {
            const char* metric = pg::product::kIsInstrument ? "rms_db" : "sine_gain_db";
            const double goal = pg::product::kIsInstrument ? -30.0 : -6.0;
            juce::var in = input({ { "tune", juce::Array<juce::var>{ juce::var(levelDial) } },
                                   { "goals", juce::Array<juce::var>{ input({ { "metric", metric }, { "target", goal }, { "tolerance", 0.2 } }) } } });
            if constexpr (pg::product::kIsInstrument)
                in.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
            ss->add(fake::Response::ok(fake::Sse().start().tool("toolu_t1", "tune_dials", in).end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Tuned.").end()));
            const int before = turn("set the level", 2);
            const std::string result = resultText(before + 1);
            std::printf("tune_dials:\n%s\n", result.c_str());
            P.eq("tune.result", has(result, "1 of 1 goals met") && has(result, "The dials are set") ? 1 : 0, 1);
            P.eq("tune.entry", has(lastText(sa.chatState(), pg::ChatEntry::Kind::tool), "tuned " + std::string(levelDial)) ? 1 : 0, 1);
            // The dial as set measures as the goal asked.
            pg::measure::Session session(sp.editorPort().draft().files);
            pg::measure::Request r;
            if constexpr (pg::product::kIsInstrument)
                r.notes = { 57 };
            const float plain = pg::plainOf(sp.control(dialSlot), sp.getParameters()[dialSlot]->getValue());
            r.dials[levelDial] = plain;
            r.want = { metric };
            const double got = session.measure(r).values[metric];
            std::printf("tune_dials: %s %.2f, %s %.2f\n", levelDial, static_cast<double>(plain), metric, got);
            P.near("tune.dial_measures", got, goal, 0.25);
            // Two targets on that metric, met together about the middle of the dial's range (the search's second point),
            // from 3 dB under it, where one is hit and the other, counted for little, just missed: the start scores less,
            // and the dial is still set where both are met.
            {
                const pg::Control k = sp.control(dialSlot);
                const float middle = pg::plainOf(k, 0.5f);
                const auto measuredAt = [&](float dial) {
                    pg::measure::Request m = r;
                    m.dials[levelDial] = dial;
                    return session.measure(m).values[metric];
                };
                const double there = measuredAt(middle), here = measuredAt(middle - 3.0f), d = there - here;
                sp.getParameters()[dialSlot]->setValueNotifyingHost(pg::normOf(k, middle - 3.0f));
                sp.poll();
                juce::var both = input({ { "tune", juce::Array<juce::var>{ juce::var(levelDial) } },
                                         { "goals", juce::Array<juce::var>{
                                                        input({ { "metric", metric }, { "target", here }, { "tolerance", 1.1 * d } }),
                                                        input({ { "metric", metric }, { "target", there + 0.5 * d }, { "tolerance", 0.9 * d }, { "weight", 0.1 } }) } } });
                if constexpr (pg::product::kIsInstrument)
                    both.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                const std::string said = allText(sa.mcpCall("tune_dials", both));
                sp.poll();
                const float now = pg::plainOf(k, sp.getParameters()[dialSlot]->getValue());
                std::printf("tune_dials, two targets met together (the dial now %.2f, the middle %.2f):\n%s\n", static_cast<double>(now),
                            static_cast<double>(middle), said.c_str());
                P.eq("tune.every_goal_met_set", has(said, "2 of 2 goals met (1 as the dials were)") && has(said, "The dials are set to the best values")
                                                    && std::fabs(now - middle) < 0.01f ? 1 : 0, 1);
                sp.getParameters()[dialSlot]->setValueNotifyingHost(pg::normOf(k, plain));
                sp.poll();
            }
            // The editor's files tuned with a dial the program that plays has not (added, not run yet): the dial it has is
            // set, the other is named as not set (with its value and how to set it), never "the dials are set".
            {
                const pg::Draft played = sp.editorPort().draft();
                pg::Draft added = played;
                std::string& text = added.files[0].text;
                const std::size_t at = text.find("{\n    param float ");
                text.insert(at + 2, "    param float spare [[fminus::range(0, 1)]] [[fminus::default(0.5)]];\n");
                sp.editorPort().setDraft(added);
                juce::var both = input({ { "tune", juce::Array<juce::var>{ juce::var(levelDial), "spare" } },
                                         { "goals", juce::Array<juce::var>{ input({ { "metric", metric }, { "target", goal + 6.0 },
                                                                                    { "tolerance", 0.2 } }) } } });
                if constexpr (pg::product::kIsInstrument)
                    both.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                const float levelBefore = sp.getParameters()[dialSlot]->getValue();
                const pg::ChatAgent::McpResult tuned = sa.mcpCall("tune_dials", both);
                const std::string said = allText(tuned);
                sp.poll();
                std::printf("tune_dials with a dial only the editor's files have:\n%s\n", said.c_str());
                P.eq("tune.missing_dial_said", !tuned.isError && !has(said, "The dials are set to the best values")
                                                   && has(said, "The program that plays has no dial spare") && has(said, "run_program") ? 1 : 0, 1);
                P.eq("tune.missing_dial_others_set", has(said, "Set " + std::string(levelDial) + " to the best value")
                                                         && sp.getParameters()[dialSlot]->getValue() != levelBefore ? 1 : 0, 1);
                sp.editorPort().setDraft(played);
            }
            // A goal no dial can have measured (a single note's with two, a distortion's over too short a window) is left out
            // of the count, in the result and in the chat's row alike.
            {
                juce::var some = input({ { "tune", juce::Array<juce::var>{ juce::var(levelDial) } },
                                         { "apply", false },
                                         { "goals", juce::Array<juce::var>{ input({ { "metric", metric }, { "target", goal + 3.0 }, { "tolerance", 0.2 } }),
                                                                            input({ { "metric", pg::product::kIsInstrument ? "inharmonic_db" : "thd_db" },
                                                                                    { "max", 0.0 } }) } } });
                if constexpr (pg::product::kIsInstrument)
                    some.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57, 64 });
                else
                    some.getDynamicObject()->setProperty("window", input({ { "from", 0.5 }, { "to", 0.52 } }));
                const std::string said = allText(sa.mcpCall("tune_dials", some));
                const std::string row = lastText(sa.chatState(), pg::ChatEntry::Kind::tool);
                std::printf("tune_dials with a goal left out:\n%s\n%s\n", row.c_str(), said.c_str());
                P.eq("tune.left_out_uncounted", has(said, "1 of 1 goals met (0 as the dials were; 1 left out, below)")
                                                    && has(row, "tuned " + std::string(levelDial) + ": 1 of 1 goals met in ") ? 1 : 0, 1);
            }
            // An int or an unknown dial: an error result.
            ss->add(fake::Response::ok(fake::Sse()
                                               .start()
                                               .tool("toolu_t2", "tune_dials",
                                                     input({ { "tune", juce::Array<juce::var>{ "nothing" } },
                                                             { "goals", juce::Array<juce::var>{ input({ { "metric", metric }, { "max", 0.0 } }) } } }))
                                               .end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Hm.").end()));
            const int b2 = turn("tune nothing", 2);
            P.eq("tune.unknown_dial", has(resultText(b2 + 1), "no dial 'nothing'") ? 1 : 0, 1);

            // A sweep: the dial at two values, a bare goal's metric at each, side by side; the dial left where it was. A
            // sweep that is no list of numbers is refused.
            const float dialBefore = sp.getParameters()[dialSlot]->getValue();
            juce::var sweepIn = input({ { "tune", juce::Array<juce::var>{ juce::var(levelDial) } },
                                        { "sweep", juce::Array<juce::var>{ -12.0, -6.0 } },
                                        { "goals", juce::Array<juce::var>{ input({ { "metric", metric } }) } } });
            if constexpr (pg::product::kIsInstrument)
                sweepIn.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
            ss->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_t3", "tune_dials", sweepIn)
                                           .tool("toolu_t4", "tune_dials",
                                                 input({ { "tune", juce::Array<juce::var>{ juce::var(levelDial) } },
                                                         { "sweep", "loud" },
                                                         { "goals", juce::Array<juce::var>{ input({ { "metric", metric } }) } } }))
                                           .end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Swept.").end()));
            const int b3 = turn("how does the level follow the dial?", 2);
            const std::string swept = resultText(b3 + 1, 0), notList = resultText(b3 + 1, 1);
            std::printf("tune_dials, a sweep:\n%s\n%s\n", swept.c_str(), notList.c_str());
            P.eq("tune.sweep_table", has(swept, "Swept " + std::string(levelDial) + " over 2 values (")
                                         && has(swept, " | " + std::string(metric) + "\n-12 | ")
                                         && has(swept, "\n-6 | ")
                                         && has(swept, "No dial was set: a sweep only measures (set_dial sets one).")
                                         ? 1 : 0, 1);
            P.eq("tune.sweep_sets_nothing", sp.getParameters()[dialSlot]->getValue() == dialBefore ? 1 : 0, 1);
            bool sweptEntry = false;
            for (const pg::ChatEntry& e : sa.chatState().entries)
                sweptEntry = sweptEntry || (e.kind == pg::ChatEntry::Kind::tool && has(e.text, "swept " + std::string(levelDial) + " over 2 values"));
            P.eq("tune.sweep_entry", sweptEntry ? 1 : 0, 1);
            P.eq("tune.sweep_not_list", has(notList, "sweep is a list of 1 to 32 values of the one dial in tune.") ? 1 : 0, 1);
        }

        // ---- TRIAL ---------------------------------------------------------------------------------------------------------
        const juce::var halve = input({ { "file", "program.fm" },
                                        { "old_text", "const float g = expf(0.115129255f * " },
                                        { "new_text", "const float g = 0.5f * expf(0.115129255f * " } });
        {
            const pg::Sources before = sp.editorPort().draft().files;
            juce::Array<juce::var> good, bad;
            good.add(halve);
            good.add(input({ { "name", "extra.fm" }, { "content", "// a file of the trial's\n" } }));
            bad.add(input({ { "file", "program.fm" }, { "old_text", "no such passage" }, { "new_text", "x" } }));
            juce::Array<juce::var> phrase;
            phrase.add(input({ { "note", 57 }, { "at", 0.1 }, { "len", 0.3 } }));
            phrase.add(input({ { "note", 57 }, { "at", 0.3 }, { "len", 0.3 } }));
            juce::Array<juce::var> moves;
            moves.add(input({ { "dial", levelDial }, { "at", 0.2 }, { "to", -30.0 }, { "over", 0.2 } }));
            const juce::var played = pg::product::kIsInstrument ? input({ { "phrase", phrase } }) : input({ { "automate", moves } });
            const juce::var recorded = input({ { pg::product::kIsInstrument ? "phrase" : "input", "capture" } });
            ss->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_x1", "measure_output", input({ { "try_edits", good } }))
                                           .tool("toolu_x2", "measure_output", input({ { "try_edits", bad } }))
                                           .tool("toolu_x3", "measure_output", input({ { "scenario", played } }))
                                           .tool("toolu_x4", "measure_output", input({ { "scenario", input({ { "rate", 5.0 } }) } }))
                                           .tool("toolu_x5", "set_checks",
                                                 input({ { "checks", juce::Array<juce::var>{ input({ { "label", "No alerts as played" },
                                                                                                     { "metric", "alerts" },
                                                                                                     { "max", 0.5 },
                                                                                                     { "scenario", played } }) } } }))
                                           .tool("toolu_x6", "set_checks",
                                                 input({ { "checks", juce::Array<juce::var>{ input({ { "metric", "alerts" },
                                                                                                     { "max", 0.5 },
                                                                                                     { "scenario", recorded } }) } } }))
                                           .end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Tried.").end()));
            const int at = turn("would halving the level help?", 2);
            const std::string tried = resultText(at + 1, 0), refused = resultText(at + 1, 1), scenario = resultText(at + 1, 2),
                              unfit = resultText(at + 1, 3);
            std::printf("try_edits:\n%s\n%s\nscenario:\n%s\n%s\n", tried.c_str(), refused.c_str(), scenario.c_str(), unfit.c_str());
            P.eq("trial.first_line", tried.rfind("With 2 trial edits; nothing in the plugin changed.\n", 0) == 0
                                         && has(tried, "Rendered offline") ? 1 : 0, 1);
            const juce::Array<juce::var> results = arr(lastUser(at + 1).getProperty("content", {}));
            P.eq("trial.refused_names_it", results.size() == 6 && static_cast<bool>(results[1].getProperty("is_error", false))
                                                && has(refused, "Trial edit 1 (program.fm): old_text does not occur") ? 1 : 0, 1);
            P.eq("trial.editor_untouched", sp.editorPort().draft().files == before ? 1 : 0, 1);
            P.eq("trial.turn_ended", ss->postCount() == at + 2 && !sa.chatState().busy ? 1 : 0, 1);
            P.eq("scenario.through_agent", has(scenario, "Scenario: ") ? 1 : 0, 1);
            P.eq("scenario.refused_names_it", results.size() == 6 && static_cast<bool>(results[3].getProperty("is_error", false))
                                                  && has(unfit, "scenario.rate: rate is 8000 to 192000") ? 1 : 0, 1);
            // A check cannot play the recording (gone after a reload, it would fail for ever); the checks stay as set.
            P.eq("scenario.check_no_capture", static_cast<bool>(results[5].getProperty("is_error", false))
                                                  && has(resultText(at + 1, 5), "a check cannot play the recording") ? 1 : 0, 1);
            // A check keeps its scenario: measured in it, saved with it, loaded with it.
            const std::string saved = sa.saveState();
            P.eq("scenario.check_kept", has(resultText(at + 1, 4), "Checks: 1 of 1 pass") && has(saved, "\"scenario\"")
                                            && has(saved, pg::product::kIsInstrument ? "\"phrase\"" : "\"automate\"") ? 1 : 0, 1);
            sa.loadState(saved);
            P.eq("scenario.check_loads", sa.saveState() == saved ? 1 : 0, 1);
            sa.clearChecks();
        }

        // ---- COMPARE -------------------------------------------------------------------------------------------------------
        {
            juce::Array<juce::var> edits;
            edits.add(halve);
            ss->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_y1", "compare", input({ { "a", "editor" }, { "b", "editor" }, { "try_edits", edits } }))
                                           .tool("toolu_y2", "compare", input({ { "a", "version:1" }, { "b", "editor" } }))
                                           .tool("toolu_y3", "compare",
                                                 input({ { "a", "editor" },
                                                         { "b", input({ { "dials", input({ { levelDial, pg::product::kIsInstrument ? -32.0 : -6.0 } }) } }) },
                                                         { "picture", true } }))
                                           .tool("toolu_y4", "compare",
                                                 input({ { "a", "editor" },
                                                         { "b", input({ { "dials", input({ { levelDial, pg::product::kIsInstrument ? -32.0 : -6.0 } }) } }) },
                                                         { "dials", "current" } }))
                                           .end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Compared.").end()));
            const int at = turn("what would halving change?", 2);
            const std::string halved = resultText(at + 1, 0), noProject = resultText(at + 1, 1);
            std::printf("compare:\n%s\n%s\n", halved.c_str(), noProject.c_str());
            P.eq("compare.trial_gain", halved.rfind("With 1 trial edit; nothing in the plugin changed.\n", 0) == 0
                                           && has(halved, "Best fit: B = 0.500 x A (-6.0 dB), no delay") ? 1 : 0, 1);
            P.eq("compare.source_line", has(halved, "Source, B against A: program.fm +1 -1; the same dials") ? 1 : 0, 1);
            P.eq("compare.no_project", has(noProject, "no project is open") ? 1 : 0, 1);
            P.eq("compare.entry", has(lastText(sa.chatState(), pg::ChatEntry::Kind::tool), "compared two sounds") ? 1 : 0, 1);
            // dials "current" keeps a {dials} side's own: B is still quieter.
            const std::string current = resultText(at + 1, 3);
            P.eq("compare.current_keeps_given", has(current, "Best fit: B = ") && !has(current, "Identical bits") ? 1 : 0, 1);
            // The picture: both levels and spectra, a PNG of 1120 x 560 with the words after it.
            std::string data, words;
            const juce::Array<juce::var> results = arr(lastUser(at + 1).getProperty("content", {}));
            for (const juce::var& b : arr(results.size() > 2 ? results[2].getProperty("content", {}) : juce::var()))
            {
                if (str(b, "type") == "image")
                    data = str(b.getProperty("source", {}), "data");
                if (str(b, "type") == "text")
                    words = str(b, "text");
            }
            juce::MemoryOutputStream png;
            juce::Base64::convertFromBase64(png, juce::String(data));
            juce::File(juce::String(probe::outPath("plugin.chat.compare.png"))).replaceWithData(png.getData(), png.getDataSize());
            const juce::Image img = juce::ImageFileFormat::loadFrom(png.getData(), png.getDataSize());
            P.eq("compare.picture", img.getWidth() == 1120 && img.getHeight() == 560 && has(words, "Best fit") ? 1 : 0, 1);

            // b_rate: the editor's files at 48 and 96 kHz, compared by what is the same at every rate (the levels, the
            // bands, the metrics), not sample by sample, and drawn with no difference line; a rate it does not take, and
            // an effect's noise (its level per hertz moves with the rate), refused.
            ss->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_y5", "compare", input({ { "a", "editor" }, { "b", "editor" }, { "b_rate", 96000 }, { "picture", true } }))
                                           .tool("toolu_y6", "compare", input({ { "a", "editor" }, { "b", "editor" }, { "b_rate", 1000 } }))
                                           .tool("toolu_y7", "compare",
                                                 input({ { "a", "editor" },
                                                         { "b", "editor" },
                                                         { "b_rate", 96000 },
                                                         { "scenario", input({ { "input", "noise" } }) } }))
                                           .tool("toolu_y8", "compare", input({ { "a", "editor" }, { "b", "editor" }, { "b_rate", 22050 } }))
                                           .tool("toolu_y9", "compare",
                                                 pg::product::kIsInstrument
                                                     ? input({ { "a", "editor" }, { "b", "editor" }, { "b_rate", 48000 } })
                                                     : input({ { "a", "editor" },
                                                               { "b", "editor" },
                                                               { "b_rate", 48000 },
                                                               { "scenario", input({ { "input", "noise" } }) } }))
                                           .end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Compared.").end()));
            const int rt = turn("does it sound the same at 96 kHz?", 2);
            const std::string rateLow = resultText(rt + 1, 1), rateNoise = resultText(rt + 1, 2);
            const std::string rateUnder = resultText(rt + 1, 3), rateSame = resultText(rt + 1, 4);
            std::string rateWords, rateData;
            const juce::Array<juce::var> rateResults = arr(lastUser(rt + 1).getProperty("content", {}));
            for (const juce::var& b : arr(!rateResults.isEmpty() ? rateResults[0].getProperty("content", {}) : juce::var()))
            {
                if (str(b, "type") == "image")
                    rateData = str(b.getProperty("source", {}), "data");
                if (str(b, "type") == "text")
                    rateWords = str(b, "text");
            }
            std::printf("compare at two rates:\n%s\n%s\n%s\n%s\n", rateWords.c_str(), rateLow.c_str(), rateNoise.c_str(),
                        rateUnder.c_str());
            P.eq("compare.rates_lines", has(rateWords, ", A at 48000 Hz and B at 96000 Hz, in blocks of ")
                                            && has(rateWords, "\nA renders at 48000 Hz and B at 96000 Hz: compared by what is the same "
                                                              "at every rate (the levels, the octave bands, the metrics), not sample by sample.\n")
                                            && !has(rateWords, "Best fit") && !has(rateWords, "Identical bits")
                                            ? 1 : 0, 1);
            P.eq("compare.rates_agree", has(rateWords, "\nThe metrics agree within their tolerances (") ? 1 : 0, 1);
            P.eq("compare.rates_picture_words", has(rateWords, "(none at two rates: no sample lines up)") ? 1 : 0, 1);
            juce::MemoryOutputStream ratePng;
            juce::Base64::convertFromBase64(ratePng, juce::String(rateData));
            juce::File(juce::String(probe::outPath("plugin.chat.compare.rates.png"))).replaceWithData(ratePng.getData(), ratePng.getDataSize());
            const juce::Image rateImg = juce::ImageFileFormat::loadFrom(ratePng.getData(), ratePng.getDataSize());
            P.eq("compare.rates_picture", rateImg.getWidth() == 1120 && rateImg.getHeight() == 560 ? 1 : 0, 1);
            P.eq("compare.rates_low_refused", has(rateLow, "b_rate is B's rate in Hz, 8000 to 192000 (40000 or more when it "
                                                           "differs from A's).") ? 1 : 0, 1);
            P.eq("compare.rates_noise_refused",
                 pg::product::kIsInstrument || has(rateNoise, "b_rate takes the sweep (its input at two rates)") ? 1 : 0, 1);
            // Two rates under 40 kHz refused (a side would lack 20 Hz to 20 kHz); b_rate at A's own rate the ordinary
            // comparison, the effect's noise with it.
            P.eq("compare.rates_under_40k_refused",
                 has(rateUnder, "At two rates both are 40000 Hz or more, so that both hold 20 Hz to 20 kHz: A renders at 48000 Hz "
                                "and b_rate is 22050.") ? 1 : 0, 1);
            P.eq("compare.rates_same_rate", has(rateSame, "Identical bits") && !has(rateSame, "A renders at") ? 1 : 0, 1);

            // previous_run: what played before the last run that changed it. A fresh plugin has none; here, the halving
            // edited and run, previous_run against playing is that halving (before the message thread takes the new
            // program, and after), and run back, the other way.
            {
                pg::Processor fresh;
                const pg::ChatAgent::McpResult none = fresh.chatAgent().mcpCall("compare", input({ { "a", "previous_run" }, { "b", "editor" } }));
                P.eq("compare.previous_none", none.isError && has(allText(none), "Nothing played before the last run: no run has changed "
                                                                                 "the program since the plugin opened") ? 1 : 0, 1);
            }
            const juce::var halveFile = input({ { "name", "program.fm" },
                                                { "old_text", "const float g = expf(0.115129255f * " },
                                                { "new_text", "const float g = 0.5f * expf(0.115129255f * " } });
            const juce::var unhalve = input({ { "name", "program.fm" },
                                              { "old_text", "const float g = 0.5f * expf(0.115129255f * " },
                                              { "new_text", "const float g = expf(0.115129255f * " } });
            const juce::var previous = input({ { "a", "previous_run" }, { "b", "playing" } });
            P.eq("compare.previous_halve_edit", !sa.mcpCall("edit_file", halveFile).isError && !sa.mcpCall("run_program", input({})).isError ? 1 : 0, 1);
            const std::string halvedRun = toolText(sa.mcpCall("compare", previous));   // the run not yet taken by poll()
            sp.poll();
            const std::string halvedPolled = toolText(sa.mcpCall("compare", previous));
            P.eq("compare.previous_undo_edit", !sa.mcpCall("edit_file", unhalve).isError && !sa.mcpCall("run_program", input({})).isError ? 1 : 0, 1);
            sp.poll();
            const std::string doubled = toolText(sa.mcpCall("compare", previous));
            std::printf("compare previous_run:\n%s\n%s\n", halvedRun.c_str(), doubled.c_str());
            P.eq("compare.previous_halved", has(halvedRun, "A is what played before the last run; B is the program that plays.")
                                                && has(halvedRun, "Best fit: B = 0.500 x A (-6.0 dB), no delay")
                                                && has(halvedRun, "Source, B against A: program.fm +1 -1")
                                                && halvedPolled == halvedRun
                                                ? 1 : 0, 1);
            P.eq("compare.previous_back", has(doubled, "Best fit: B = 2.000 x A (+6.0 dB), no delay") ? 1 : 0, 1);
            // A state loaded (a host's recall, a project reopened) is no run: nothing played before its program, though a
            // new processor plays Init until then (this program is not Init).
            {
                juce::MemoryBlock state;
                sp.getStateInformation(state);
                pg::Processor loaded;
                loaded.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
                const pg::ChatAgent::McpResult noneLoaded = loaded.chatAgent().mcpCall("compare", previous);
                const std::string loadedFile = toolText(loaded.chatAgent().mcpCall("read_file", input({ { "name", "program.fm" } })));
                P.eq("compare.previous_none_loaded",
                     noneLoaded.isError
                             && has(allText(noneLoaded), "Nothing played before the last run: no run has changed the program since "
                                                         "the plugin opened or loaded its session")
                             && has(loadedFile, "const float g = expf(0.115129255f * ")
                         ? 1 : 0, 1);
            }
        }

        // ---- TRACE ---------------------------------------------------------------------------------------------------------
        {
            const pg::Sources before = sp.editorPort().draft().files;
            juce::Array<juce::var> nanEdit;
            nanEdit.add(input({ { "file", "program.fm" },
                                { "old_text", "const float g = expf(0.115129255f * " },
                                { "new_text", "const float g = 0.0f / 0.0f + expf(0.115129255f * " } }));
            ss->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_t1", "trace", input({ { "find", "any" } }))
                                           .tool("toolu_t2", "trace", input({ { "find", "nan" }, { "try_edits", nanEdit } }))
                                           .tool("toolu_t3", "trace", input({ { "source", "capture" } }))
                                           .tool("toolu_t4", "trace", input({ { "find", "boom" } }))
                                           .end("tool_use")));
            ss->add(fake::Response::ok(fake::Sse().start().text("Traced.").end()));
            const int at = turn("where does it go wrong?", 2);
            const std::string clean = resultText(at + 1, 0), nan = resultText(at + 1, 1), capture = resultText(at + 1, 2),
                              unknown = resultText(at + 1, 3);
            std::printf("trace:\n%s\n%s\n%s\n%s\n", clean.c_str(), nan.c_str(), capture.c_str(), unknown.c_str());
            P.eq("trace.clean", clean.rfind("Traced offline (nothing that plays changed): the editor's files.\n", 0) == 0
                                    && has(clean, "Nothing found; checked: ") && has(clean, "gave the same bits") ? 1 : 0, 1);
            P.eq("trace.trial_nan", nan.rfind("With 1 trial edit; nothing in the plugin changed.\n", 0) == 0
                                        && has(nan, "Not a number at 0.000 s (sample 0)") && has(nan, "lives in a local") ? 1 : 0, 1);
            P.eq("trace.editor_untouched", sp.editorPort().draft().files == before ? 1 : 0, 1);
            const juce::Array<juce::var> results = arr(lastUser(at + 1).getProperty("content", {}));
            P.eq("trace.capture_refused", results.size() == 4 && static_cast<bool>(results[2].getProperty("is_error", false))
                                              && has(capture, "nothing recorded yet") ? 1 : 0, 1);
            P.eq("trace.find_refused", results.size() == 4 && static_cast<bool>(results[3].getProperty("is_error", false))
                                           && has(unknown, "find is one of") ? 1 : 0, 1);
            P.eq("trace.entry", has(lastText(sa.chatState(), pg::ChatEntry::Kind::tool), "traced the sound") ? 1 : 0, 1);
            // The render as measure_output's: the notes, the times and the dials asked for (the same dials rendered).
            juce::var asked = input({ { "dials", input({ { levelDial, pg::product::kIsInstrument ? -30.0 : -6.0 } }) }, { "hold_seconds", 0.3 },
                                      { "tail_seconds", 0.2 } });
            if constexpr (pg::product::kIsInstrument)
                asked.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57, 64 });
            const std::string measured = toolText(sa.mcpCall("measure_output", asked));
            asked.getDynamicObject()->setProperty("find", "any");
            const std::string traced = toolText(sa.mcpCall("trace", asked));
            const std::size_t d0 = measured.find("Dials: ");
            const std::string dials = d0 == std::string::npos ? std::string() : measured.substr(d0 + 7, measured.find(".\n", d0) - d0 - 7);
            std::printf("trace with dials and notes:\n%s\nmeasure_output's dials: %s\n", traced.c_str(), dials.c_str());
            P.eq("trace.render_as_measured", !dials.empty() && has(dials, std::string(levelDial) + (pg::product::kIsInstrument ? " -30" : " -6"))
                                                 && has(traced, "; dials " + dials + "; in calls of 16 samples.")
                                                 && has(traced, pg::product::kIsInstrument ? "Notes 57 (A3) 64 (E4)" : "for 0.30 s") ? 1 : 0, 1);
        }

        // ---- EXPORT --------------------------------------------------------------------------------------------------------
        {
            namespace ms = pg::measure;
            // The render hash a report shows ("Render hash: <16 hex> (...)"), "" with none.
            const auto hashIn = [](const std::string& text, std::size_t from = 0) {
                const std::size_t at = text.find("Render hash: ", from);
                return at == std::string::npos ? std::string() : text.substr(at + 13, ms::kHashShown);
            };
            juce::var plain = input({ { "hold_seconds", 0.3 }, { "tail_seconds", 0.2 }, { "dials_from", "defaults" } });
            if constexpr (pg::product::kIsInstrument)
                plain.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
            const std::string m1 = toolText(sa.mcpCall("measure_output", plain));
            const std::string m2 = toolText(sa.mcpCall("measure_output", plain));
            juce::var moved = juce::JSON::parse(juce::JSON::toString(plain));
            moved.getDynamicObject()->setProperty("dials", input({ { levelDial, pg::product::kIsInstrument ? -30.0 : -6.0 } }));
            const std::string m3 = toolText(sa.mcpCall("measure_output", moved));
            std::printf("export: measure_output's hashes %s, %s, %s (the dial moved)\n", hashIn(m1).c_str(), hashIn(m2).c_str(),
                        hashIn(m3).c_str());
            P.eq("export.measure_hash_line", hashIn(m1).size() == ms::kHashShown
                                                 && has(m1, pg::product::kIsInstrument ? "(SHA-256 of the float32 samples, L R interleaved, of "
                                                                                         "the render of the note held).\nMetrics: "
                                                                                       : "(SHA-256 of the float32 samples, L R interleaved, of "
                                                                                         "the sine's, the noise's, the impulse's and silence's "
                                                                                         "renders, in turn).\nMetrics: ") ? 1 : 0, 1);
            P.eq("export.measure_hash_stable", !hashIn(m1).empty() && hashIn(m1) == hashIn(m2) ? 1 : 0, 1);
            P.eq("export.measure_hash_differs", !hashIn(m3).empty() && hashIn(m3) != hashIn(m1) ? 1 : 0, 1);
            const std::string viewed = toolText(sa.mcpCall("view_sound", plain));
            const std::string cmp = toolText(sa.mcpCall("compare", input({ { "a", "editor" }, { "b", "editor" } })));
            const std::size_t hA = cmp.find("Render hashes: A ");
            const std::string ha = hA == std::string::npos ? std::string() : cmp.substr(hA + 17, ms::kHashShown);
            const std::string hb = hA == std::string::npos ? std::string() : cmp.substr(hA + 17 + ms::kHashShown + 4, ms::kHashShown);
            std::printf("export: view_sound's hash %s; compare's A %s, B %s\n", hashIn(viewed).c_str(), ha.c_str(), hb.c_str());
            P.eq("export.view_sound_hash", hashIn(viewed).size() == ms::kHashShown ? 1 : 0, 1);
            P.eq("export.compare_hashes", ha.size() == ms::kHashShown && ha == hb && has(cmp, ", B " + ha + " (SHA-256 of each side's") ? 1 : 0, 1);
            if constexpr (pg::product::kIsInstrument)   // the same render (the voices on the absolute grid)
                P.eq("export.view_sound_is_measure_outputs", !hashIn(viewed).empty() && hashIn(viewed) == hashIn(m1) ? 1 : 0, 1);
            {
                // A window past the render's end (0.50 s) renders on to its own end, which the hash leaves out: the same
                // sound hashes the same, and the line says what it is of (the effect's measure_output is never lengthened).
                juce::var late = juce::JSON::parse(juce::JSON::toString(plain));
                late.getDynamicObject()->setProperty("window", input({ { "from", 0.1 }, { "to", 2.0 } }));
                const std::string mw = toolText(sa.mcpCall("measure_output", late)), vw = toolText(sa.mcpCall("view_sound", late));
                std::printf("export: with a window to 2 s, measure_output's hash %s, view_sound's %s\n", hashIn(mw).c_str(), hashIn(vw).c_str());
                P.eq("export.window_hash_same", !hashIn(mw).empty() && hashIn(mw) == hashIn(m1) && !hashIn(vw).empty() && hashIn(vw) == hashIn(viewed)
                                                    && has(vw, "of the render up to its own end (0.50 s), not the window's part past it).")
                                                    && (!pg::product::kIsInstrument
                                                        || has(mw, "of the render of the note held up to its own end (0.50 s), not the window's part past it)."))
                                                    ? 1 : 0, 1);
            }

            // The export: the effect's program with a counter (a trial edit), the synth's own fields.
            juce::var ask = input({ { "hold_seconds", 0.5 }, { "tail_seconds", 0.2 }, { "dials_from", "defaults" },
                                    { "export", input({ { "every", 480 }, { "name", "probe export" } }) } });
            if constexpr (pg::product::kIsInstrument)
            {
                ask.getDynamicObject()->setProperty("notes", juce::Array<juce::var>{ 57 });
                ask.getDynamicObject()->setProperty("fields", juce::Array<juce::var>{ "env", "held" });
            }
            else
            {
                juce::Array<juce::var> counter;
                counter.add(input({ { "name", "program.fm" },
                                    { "content", "module Effect\n{\n    param float gain [[fminus::range(-24, 24)]] [[fminus::default(0)]];\n"
                                                 "    int count;\n    void process(float* restrict left, float* restrict right, int n)\n"
                                                 "    {\n        const float g = expf(0.115129255f * gain[0]);\n"
                                                 "        for (int i = 0; i < n; ++i)\n        {\n            count += 1;\n"
                                                 "            left[i] *= g;\n            right[i] *= g;\n        }\n    }\n};\n" } }));
                ask.getDynamicObject()->setProperty("try_edits", counter);
                ask.getDynamicObject()->setProperty("fields", juce::Array<juce::var>{ "count" });
            }
            // The sandbox's renders folder emptied first (an export never replaces a file, so a run's names would be
            // numbered after the last run's); only under CTest, never the user's folder.
            if (const char* prefs = std::getenv((std::string(pg::product::kEnvPrefix) + "PREFS_DIR").c_str()); prefs != nullptr && *prefs != '\0')
                juce::File(juce::String::fromUTF8(prefs)).getChildFile("renders").deleteRecursively();
            const pg::ChatAgent::McpResult ex = sa.mcpCall("trace", ask);
            const std::string exported = toolText(ex);
            std::printf("trace with export:\n%s\n", exported.c_str());
            const std::string lead = std::string("Exported on ") + pg::kThisMachine + " (the user can open these) to ";
            const std::size_t d0 = exported.find(lead);
            const std::string dir = d0 == std::string::npos ? std::string() : exported.substr(d0 + lead.size(), exported.find(":\n", d0) - d0 - lead.size());
            const juce::File folder(juce::String::fromUTF8(dir.c_str()));
            const juce::File wavFile = folder.getChildFile("probe export.wav"), csvFile = folder.getChildFile("probe export.csv"),
                             inFile = folder.getChildFile("probe export input.wav");
            P.eq("export.written", !ex.isError && !dir.empty() && folder.getFileName() == "renders" && wavFile.existsAsFile()
                                       && csvFile.existsAsFile() && inFile.existsAsFile() == !pg::product::kIsInstrument ? 1 : 0, 1);
            juce::MemoryBlock wavBytes;
            wavFile.loadFileAsData(wavBytes);
            ms::Wav wav;
            std::string wavWhy;
            const bool read = ms::readWav(std::span<const uint8_t>(static_cast<const uint8_t*>(wavBytes.getData()), wavBytes.getSize()), wav, wavWhy);
            const std::size_t frames = static_cast<std::size_t>(0.7 * 48000.0);
            P.eq("export.wav_read", read && wav.isFloat && wav.bits == 32 && wav.rate == 48000 && wav.channels == 2 && wav.l.size() == frames ? 1 : 0, 1);
            {
                ms::Sha256 h;
                const std::size_t data = wavBytes.getSize() - frames * 8;
                h.add(static_cast<const char*>(wavBytes.getData()) + data, frames * 8);
                const std::string hex = h.hex();
                std::printf("export: the WAV's data hashes to %s; the result's render hash %s\n", hex.c_str(), hashIn(exported).c_str());
                P.eq("export.wav_is_the_render_hash", read && !hashIn(exported).empty() && hex.rfind(hashIn(exported), 0) == 0
                                                          && ms::renderHash(wav.l, wav.r) == hex ? 1 : 0, 1);
                if constexpr (pg::product::kIsInstrument)   // the same render as measure_output's
                {
                    juce::var same = juce::JSON::parse(juce::JSON::toString(ask));
                    same.getDynamicObject()->removeProperty("export");
                    same.getDynamicObject()->removeProperty("fields");
                    P.eq("export.trace_hash_is_measure_outputs", hashIn(toolText(sa.mcpCall("measure_output", same))) == hashIn(exported) ? 1 : 0, 1);
                }
            }
            const juce::StringArray rows = juce::StringArray::fromLines(csvFile.loadFileAsString().trimEnd());
            const std::size_t want = frames / 480;
            int right = 0;
            for (int k = 1; k < rows.size(); ++k)
            {
                const juce::StringArray cells = juce::StringArray::fromTokens(rows[k], ",", "");
                if constexpr (pg::product::kIsInstrument)
                    right += cells.size() == 4 && cells[3] == (cells[1].getIntValue() <= 24000 ? "1" : "0") ? 1 : 0;
                else
                    right += cells.size() == 3 && cells[2] == cells[1] && cells[1].getIntValue() == 480 * k ? 1 : 0;
            }
            std::printf("export: the CSV's %d lines, %d rows as they should be; its header %s\n", rows.size(), right, rows[0].toRawUTF8());
            P.eq("export.csv_header", rows[0] == (pg::product::kIsInstrument ? "time_s,sample,env,held" : "time_s,sample,count") ? 1 : 0, 1);
            P.eq("export.csv_rows", static_cast<int64_t>(rows.size() - 1), static_cast<int64_t>(want));
            P.eq("export.csv_values", static_cast<int64_t>(right), static_cast<int64_t>(want));
            P.eq("export.csv_rows_said", has(exported, "a row every 480 samples (0.01 s), " + std::to_string(want) + " rows, ") ? 1 : 0, 1);
            const std::string inlineLead = "The CSV inline (32 of its " + std::to_string(want) + " rows, evenly, to 6 digits):\n";
            const std::size_t i0 = exported.find(inlineLead);
            const std::string inlined = i0 == std::string::npos ? std::string() : exported.substr(i0 + inlineLead.size());
            const juce::StringArray inlineRows = juce::StringArray::fromLines(juce::String(inlined).trimEnd());
            std::printf("export: the CSV inline, %zu bytes, %d lines\n", inlined.size(), inlineRows.size());
            P.eq("export.inline_rows", inlineRows.size() == 33 && inlineRows[0] == rows[0]
                                           && inlineRows[1].startsWith("0.010000,480,") && inlineRows[32].fromFirstOccurrenceOf(",", false, false).startsWith(juce::String(480 * static_cast<int>(want)) + ",")
                                           ? 1 : 0, 1);
            P.le("export.inline_bytes", static_cast<double>(inlined.size()), 6000.0);
            // An export adds files and never replaces one (trace is no destructive tool): a file's time set back stays so.
            const juce::Time old(2001, 0, 1, 0, 0);
            {
                juce::var fewer = juce::JSON::parse(juce::JSON::toString(ask));
                fewer.getDynamicObject()->setProperty("export", input({ { "every", 480 }, { "name", "probe export" }, { "rows", 4 } }));
                wavFile.setLastModificationTime(old);
                csvFile.setLastModificationTime(old);
                const std::string again = toolText(sa.mcpCall("trace", fewer));
                P.eq("export.inline_rows_asked", has(again, "The CSV inline (4 of its ") ? 1 : 0, 1);
                P.eq("export.same_name_numbered", has(again, " (\"probe export\" was taken, and nothing is replaced):\n- probe export 2.wav: ")
                                                      && folder.getChildFile("probe export 2.wav").existsAsFile()
                                                      && folder.getChildFile("probe export 2.csv").existsAsFile()
                                                      && wavFile.getLastModificationTime() == old && csvFile.getLastModificationTime() == old ? 1 : 0, 1);
            }
            {
                // A name never reaches another export's files: "probe pair input" (the synth's WAV, the effect's too, beside
                // its own input), then "probe pair", whose input the effect would write where that WAV is: "probe pair 2".
                juce::var first = juce::JSON::parse(juce::JSON::toString(ask)), second = juce::JSON::parse(juce::JSON::toString(ask));
                first.getDynamicObject()->setProperty("export", input({ { "name", "probe pair input" } }));
                second.getDynamicObject()->setProperty("export", input({ { "name", "probe pair" } }));
                const juce::File pairInput = folder.getChildFile("probe pair input.wav");
                const bool made = !sa.mcpCall("trace", first).isError && pairInput.existsAsFile() && pairInput.setLastModificationTime(old);
                const std::string said = toolText(sa.mcpCall("trace", second));
                const std::size_t e0 = said.find(std::string("Exported on ") + pg::kThisMachine);
                std::printf("export: \"probe pair\" after \"probe pair input\": %s\n",
                            e0 == std::string::npos ? said.c_str() : said.substr(e0, said.find("\n- ", said.find("\n- ", e0) + 3) - e0).c_str());
                P.eq("export.names_kept_apart", made && pairInput.getLastModificationTime() == old
                                                    && (pg::product::kIsInstrument ? has(said, ":\n- probe pair.wav: ") && !has(said, "was taken")
                                                                                   : has(said, " (\"probe pair\" was taken, and nothing is replaced):\n- probe pair 2.wav: ")
                                                                                         && has(said, "- probe pair 2 input.wav: "))
                                                    ? 1 : 0, 1);
            }
            {
                juce::var deep = juce::JSON::parse(juce::JSON::toString(ask));
                deep.getDynamicObject()->setProperty("export", input({ { "wav", "24" }, { "name", "probe export 24" } }));
                const std::string said = toolText(sa.mcpCall("trace", deep));
                juce::MemoryBlock b24;
                folder.getChildFile("probe export 24.wav").loadFileAsData(b24);
                ms::Wav w24;
                P.eq("export.wav_24", ms::readWav(std::span<const uint8_t>(static_cast<const uint8_t*>(b24.getData()), b24.getSize()), w24, wavWhy)
                                          && w24.bits == 24 && !w24.isFloat && w24.l.size() == frames && has(said, "stereo 24-bit PCM") ? 1 : 0, 1);
            }
            {
                // Refused: a wav word it does not take, a list, a render of the recording; nothing written.
                const juce::Array<juce::File> filesBefore = folder.findChildFiles(juce::File::findFiles, false);
                const pg::ChatAgent::McpResult badWav = sa.mcpCall("trace", input({ { "export", input({ { "wav", "mp3" } }) } }));
                const pg::ChatAgent::McpResult listed = sa.mcpCall("trace", input({ { "export", true }, { "list", true } }));
                const pg::ChatAgent::McpResult captured = sa.mcpCall("trace", input({ { "export", true }, { "source", "capture" } }));
                std::printf("export refused: %s | %s | %s\n", toolText(badWav).c_str(), toolText(listed).c_str(), toolText(captured).c_str());
                P.eq("export.bad_wav_refused", badWav.isError && has(toolText(badWav), "export's wav is float32 (the default) or 24") ? 1 : 0, 1);
                P.eq("export.list_refused", listed.isError && has(toolText(listed), "list names the fields") ? 1 : 0, 1);
                P.eq("export.capture_refused", captured.isError && has(toolText(captured), "export writes no render of the user's recording") ? 1 : 0, 1);
                // Declined as a JSON string (a client that sends its arguments so): "false" is false, so a trace and no file.
                juce::var declined = juce::JSON::parse(juce::JSON::toString(ask));
                declined.getDynamicObject()->setProperty("export", "false");
                const pg::ChatAgent::McpResult no = sa.mcpCall("trace", declined);
                std::printf("export \"false\": %s\n", toolText(no).substr(0, 400).c_str());
                P.eq("export.false_string_off", !no.isError && has(toolText(no), "Traced offline") && !has(toolText(no), "Exported") ? 1 : 0, 1);
                // A string nested far deeper than a thread's stack takes is refused as no export, never parsed (Json.h).
                const pg::ChatAgent::McpResult nested = sa.mcpCall("trace", input({ { "export", juce::String::repeatedString("[", 200000) } }));
                std::printf("export nested: %s\n", toolText(nested).substr(0, 200).c_str());
                P.eq("export.deep_string_refused", nested.isError && has(toolText(nested), "export is true, or {wav, every, rows, name}") ? 1 : 0, 1);
                // The same after more members than Json.h takes: neither bound hides the other.
                juce::String wide("{");
                for (int k = 0; k < 15000; ++k)
                    wide << "\"k" << k << "\":0,";
                const pg::ChatAgent::McpResult both = sa.mcpCall("trace", input({ { "export", wide + "\"x\":" + juce::String::repeatedString("[", 1500000) } }));
                P.eq("export.wide_then_deep_refused", both.isError && has(toolText(both), "export is true, or {wav, every, rows, name}") ? 1 : 0, 1);
                P.eq("export.refused_write_nothing", folder.findChildFiles(juce::File::findFiles, false).size() == filesBefore.size() ? 1 : 0, 1);
            }
            if (const std::string no = probe::noFullDisk(); no.empty())
            {
                const juce::Array<juce::File> filesBefore = folder.findChildFiles(juce::File::findFiles, false);
                juce::var again = juce::JSON::parse(juce::JSON::toString(ask));
                again.getDynamicObject()->setProperty("export", input({ { "name", "probe full" } }));
                std::string said;
                {
                    const probe::FullDisk full(static_cast<std::size_t>(wavFile.getSize()) - 40);
                    said = toolText(sa.mcpCall("trace", again));
                }
                std::printf("export on a full disk: %s\n", said.substr(0, 400).c_str());
                P.eq("export.full_disk", has(said, "is the disk full?") && !has(said, std::string("Exported on ") + pg::kThisMachine)
                                             && folder.findChildFiles(juce::File::findFiles, false).size() == filesBefore.size() ? 1 : 0, 1);
            }
            else
                probe::skip(P, "export.full_disk", no);
            {
                // Cancelled mid-render (Claude Desktop's cancel): the trace says how far it got, and writes no file.
                const juce::Array<juce::File> filesBefore = folder.findChildFiles(juce::File::findFiles, false);
                juce::var longer = juce::JSON::parse(juce::JSON::toString(ask));
                longer.getDynamicObject()->setProperty("hold_seconds", 300.0);
                longer.getDynamicObject()->setProperty("export", input({ { "name", "probe cancelled" } }));
                pg::ChatAgent::McpResult cut;
                std::atomic<bool> finished{ false };
                std::thread desktop([&] {
                    cut = sa.mcpCall("trace", longer, 4343);
                    finished.store(true);
                });
                bool tracing = false;
                for (int tick = 0; tick < 20000 && !tracing && !finished.load(); ++tick)
                {
                    tracing = sa.chatState().activity == "Tracing the program";
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(150));
                const bool early = !finished.load();
                sa.mcpCancel(4343);
                desktop.join();
                const std::string said = toolText(cut);
                std::printf("export cancelled (%s):\n%s\n", early ? "while it rendered" : "after it ended", said.c_str());
                P.eq("export.cancel_writes_nothing", tracing && early && has(said, "Cancelled, so nothing was exported: no file was written.")
                                                         && has(said, "cancelled") && !has(said, std::string("Exported on ") + pg::kThisMachine)
                                                         && !folder.getChildFile("probe cancelled.wav").exists()
                                                         && folder.findChildFiles(juce::File::findFiles, false).size() == filesBefore.size() ? 1 : 0, 1);
            }
        }
    }

    // ---- PLANNER -------------------------------------------------------------------------------------------------------
    {
        const std::string modelBefore = agent.chatState().model;
        P.eq("planner.none_at_first", agent.chatState().planner.empty() ? 1 : 0, 1);
        agent.setPlanner("claude-not-a-model");
        P.eq("planner.unknown_refused", agent.chatState().planner.empty() ? 1 : 0, 1);
        agent.setModel("claude-sonnet-5-5");
        agent.setPlanner("claude-opus-5-5");
        P.eq("planner.chosen", agent.chatState().planner == "claude-opus-5-5" ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().thinking("The design.", "sig-plan").text("1. A sine.\n2. A level dial.").end()));
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_ap", "ask_planner",
                                                 input({ { "question", "Sine or saw?" }, { "context", "The user said bright." } }))
                                           .end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("A saw: it is brighter.").end()));
        script->add(fake::Response::ok(fake::Sse().start().text("Built it, as planned.").end()));
        const int before = script->postCount();
        agent.send("a bright lead");
        agent.waitIdle();
        P.eq("planner.posts", script->postCount() - before, 4);
        const juce::var plan = claude::parseJson(script->body(before));
        P.eq("planner.model", str(plan, "model") == "claude-opus-5-5" ? 1 : 0, 1);
        P.eq("planner.tool_choice_none", str(plan.getProperty("tool_choice", {}), "type") == "none" && !arr(plan.getProperty("tools", {})).isEmpty() ? 1 : 0, 1);
        int thinking = 0, historyThinking = 0;
        for (const auto& m : arr(plan.getProperty("messages", {})))
            for (const auto& b : arr(m.getProperty("content", {})))
                thinking += str(b, "type") == "thinking" ? 1 : 0;
        for (const auto& m : messagesOf(script->body(before + 1)))
            for (const auto& b : arr(m.getProperty("content", {})))
                historyThinking += str(b, "type") == "thinking" ? 1 : 0;
        std::printf("planner: thinking blocks in its history %d, in the builder's %d\n", thinking, historyThinking);
        P.eq("planner.no_thinking_sent", thinking, 0);
        P.ge("planner.builder_keeps_thinking", historyThinking, 1);
        const juce::Array<juce::var> planMessages = arr(plan.getProperty("messages", {}));
        const juce::var planLast = planMessages.isEmpty() ? juce::var() : planMessages[planMessages.size() - 1];
        P.eq("planner.brief", says(planLast, "a bright lead") && says(planLast, "you are the planner for this request") ? 1 : 0, 1);
        P.eq("planner.history_valid", alternates(planMessages) ? 1 : 0, 1);
        const juce::var build = claude::parseJson(script->body(before + 1));
        P.eq("planner.builder_model", str(build, "model") == "claude-sonnet-5-5" ? 1 : 0, 1);
        const juce::Array<juce::var> buildMessages = messagesOf(script->body(before + 1));
        const juce::var buildLast = buildMessages.isEmpty() ? juce::var() : buildMessages[buildMessages.size() - 1];
        P.eq("planner.plan_in_message", says(buildLast, "<plan from=\"Claude Opus 5.5\">") && says(buildLast, "1. A sine.")
                                            && !says(buildLast, "you are the planner") ? 1 : 0, 1);
        P.eq("planner.builder_history_valid", alternates(buildMessages) ? 1 : 0, 1);
        const juce::var ask = claude::parseJson(script->body(before + 2));
        const juce::Array<juce::var> askMessages = arr(ask.getProperty("messages", {}));
        const juce::var askLast = askMessages.isEmpty() ? juce::var() : askMessages[askMessages.size() - 1];
        P.eq("planner.ask_model", str(ask, "model") == "claude-opus-5-5" ? 1 : 0, 1);
        P.eq("planner.ask_question", says(askLast, "Sine or saw?") && says(askLast, "The user said bright.") ? 1 : 0, 1);
        P.eq("planner.ask_history_valid", alternates(askMessages) ? 1 : 0, 1);
        const juce::Array<juce::var> results = arr(messagesOf(script->body(before + 3)).getLast().getProperty("content", {}));
        const std::string answer = results.isEmpty() ? std::string() : str(results[0], "content");
        P.eq("planner.answer_is_result", has(answer, "The planner answers:") && has(answer, "A saw: it is brighter.") ? 1 : 0, 1);
        const pg::ChatState st = agent.chatState();
        int plans = 0, answers = 0;
        for (const pg::ChatEntry& e : st.entries)
            if (e.kind == pg::ChatEntry::Kind::plan)
            {
                ++(e.answer ? answers : plans);
                if (!e.answer)
                    P.eq("planner.entry", e.from == "Claude Opus 5.5" && has(e.text, "2. A level dial.") ? 1 : 0, 1);
            }
        P.eq("planner.entries", plans * 10 + answers, 11);
        P.eq("planner.footer", has(st.usage, "planner ") ? 1 : 0, 1);
        const std::string saved = agent.saveState();
        P.eq("planner.session", has(saved, "\"plan\"") && has(saved, "Claude Opus 5.5") ? 1 : 0, 1);

        // A planner that fails: the builder goes on without a plan, with a note.
        script->add(fake::Response::failure(400, "invalid_request_error", "the planner was refused"));
        script->add(fake::Response::ok(fake::Sse().start().text("Built it without a plan.").end()));
        const int b2 = script->postCount();
        agent.send("again");
        agent.waitIdle();
        P.eq("planner.fails_posts", script->postCount() - b2, 2);
        P.eq("planner.fails_note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "goes on without a plan") ? 1 : 0, 1);
        P.eq("planner.fails_builder", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Built it without a plan." ? 1 : 0, 1);

        // Stopped while the plan streams: the plan read so far stays on its card (never in the history), the chat says
        // "Stopped.", and nothing goes to the builder.
        fake::Response planning = fake::Response::ok(fake::Sse().start().text("1. A plan begun."));
        planning.stall = true;
        script->add(planning);
        const int bs = script->postCount();
        agent.send("plan and stop");
        for (int i = 0; i < 5000 && script->streaming.load() == 0; ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        agent.stop();
        agent.waitIdle();
        {
            const pg::ChatState ps = agent.chatState();
            P.eq("planner.stopped_posts", script->postCount() - bs, 1);
            P.eq("planner.stopped_plan_kept", !ps.entries.empty() && ps.entries.size() >= 2
                                                  && ps.entries[ps.entries.size() - 2].kind == pg::ChatEntry::Kind::plan
                                                  && ps.entries[ps.entries.size() - 2].text == "1. A plan begun." ? 1 : 0, 1);
            P.eq("planner.stopped_note", !ps.entries.empty() && ps.entries.back().kind == pg::ChatEntry::Kind::note
                                             && ps.entries.back().text == "Stopped." ? 1 : 0, 1);
            const juce::Array<juce::var> m = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
            P.eq("planner.stopped_history", !m.isEmpty() && str(m[m.size() - 1], "role") == "user"
                                                && !has(claude::toJson(m[m.size() - 1]), "A plan begun") ? 1 : 0, 1);
        }

        // No planner: ask_planner is refused, and a message goes straight to the builder.
        agent.setPlanner({});
        script->add(fake::Response::ok(fake::Sse().start().tool("toolu_ap2", "ask_planner", input({ { "question", "Which?" } })).end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("I decided.").end()));
        const int b3 = script->postCount();
        agent.send("decide");
        agent.waitIdle();
        P.eq("planner.off_posts", script->postCount() - b3, 2);
        const juce::Array<juce::var> r3 = arr(messagesOf(script->body(b3 + 1)).getLast().getProperty("content", {}));
        P.eq("planner.off_refused", !r3.isEmpty() && static_cast<bool>(r3[0].getProperty("is_error", false))
                                        && has(str(r3[0], "content"), "No planning model is chosen") ? 1 : 0, 1);
        agent.setModel(modelBefore);
    }

    // ---- ASK -----------------------------------------------------------------------------------------------------------
    {
        const auto option = [](const char* label, const char* description) {
            return input({ { "label", label }, { "description", description } });
        };
        const juce::var two = input(
            { { "questions",
                juce::Array<juce::var>{
                    input({ { "header", "Sound" },
                            { "question", "What should it sound like?" },
                            { "options", juce::Array<juce::var>{ option("Warm (Recommended)", "Analog and round"),
                                                                 option("Bright", "Glassy and digital") } } }),
                    input({ { "header", "Panel" },
                            { "question", "What should the panel show?" },
                            { "multi_select", true },
                            { "options", juce::Array<juce::var>{ option("Knobs", ""), option("Meters", "Levels, live"),
                                                                 option("A scope", "") } } }) } } });
        const juce::var one = input(
            { { "questions",
                juce::Array<juce::var>{ input({ { "question", "Mono or poly?" },
                                                { "options", juce::Array<juce::var>{ option("Poly", ""), option("Mono", "") } } }) } } });
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .text("A few questions first.")
                                           .tool("toolu_a1", "get_status", input({}))
                                           .tool("toolu_a2", "ask_user", two)
                                           .tool("toolu_a3", "ask_user", one)
                                           .end("tool_use")));
        const int before = script->postCount();
        agent.send("make me a synth");
        agent.waitIdle();
        const auto lastQuestion = [](const pg::ChatState& st) -> const pg::ChatEntry* {
            for (auto it = st.entries.rbegin(); it != st.entries.rend(); ++it)
                if (it->kind == pg::ChatEntry::Kind::question)
                    return &*it;
            return nullptr;
        };
        {
            const pg::ChatState st = agent.chatState();
            const pg::ChatEntry* q = lastQuestion(st);
            P.eq("ask.waits", st.asking && !st.busy ? 1 : 0, 1);
            P.eq("ask.one_request", script->postCount() - before, 1);
            P.eq("ask.entry_open", q != nullptr && q->open && q->questions.size() == 2 ? 1 : 0, 1);
            P.eq("ask.entry_options", q != nullptr && q->questions.size() == 2 && q->questions[0].options.size() == 2
                                              && q->questions[1].multi && q->questions[1].options[1].description == "Levels, live"
                                              && q->questions[0].header == "Sound" ? 1 : 0, 1);
            P.eq("ask.entry_text", q != nullptr && has(q->text, "What should it sound like?") && has(q->text, "- Bright") ? 1 : 0, 1);
            P.eq("ask.last_entry", !st.entries.empty() && st.entries.back().kind == pg::ChatEntry::Kind::question ? 1 : 0, 1);
        }
        // Saved while it waits: another processor's chat opens with the question still open.
        {
            const std::string saved = agent.saveState();
            pg::Processor other;
            other.chatAgent().loadState(saved);
            const pg::ChatState st = other.chatAgent().chatState();
            const pg::ChatEntry* q = lastQuestion(st);
            P.eq("ask.session_waits", st.asking && q != nullptr && q->open && q->questions.size() == 2
                                          && q->questions[1].options.size() == 3 ? 1 : 0, 1);
        }
        script->add(fake::Response::ok(fake::Sse().start().text("A warm pad, then.").end()));
        agent.answer({ "Warm (Recommended)", "Knobs, Meters" });
        agent.waitIdle();
        {
            const juce::Array<juce::var> m = messagesOf(script->body(before + 1));
            const juce::Array<juce::var> c = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            std::vector<std::string> ids;
            bool resultsFirst = true, seenText = false;
            std::string answer, second;
            for (const juce::var& b : c)
            {
                if (str(b, "type") == "tool_result")
                {
                    resultsFirst = resultsFirst && !seenText;
                    ids.push_back(str(b, "tool_use_id"));
                    if (str(b, "tool_use_id") == "toolu_a2")
                        answer = str(b, "content");
                    if (str(b, "tool_use_id") == "toolu_a3")
                        second = str(b, "content") + (static_cast<bool>(b.getProperty("is_error", false)) ? " [error]" : "");
                }
                else
                    seenText = true;
            }
            std::printf("ask: the answer's result: %s\n", answer.c_str());
            P.eq("ask.results_all", ids.size() == 3 && ids[0] == "toolu_a1" ? 1 : 0, 1);
            P.eq("ask.results_first", resultsFirst ? 1 : 0, 1);
            P.eq("ask.answer_result", has(answer, "The user answered:") && has(answer, "What should it sound like? Warm (Recommended)")
                                          && has(answer, "What should the panel show? Knobs, Meters") ? 1 : 0, 1);
            P.eq("ask.second_refused", has(second, "Only one ask_user call") && has(second, "[error]") ? 1 : 0, 1);
            const pg::ChatState st = agent.chatState();
            const pg::ChatEntry* q = lastQuestion(st);
            P.eq("ask.answered", !st.asking && q != nullptr && !q->open && q->answers.size() == 2 && q->answers[1] == "Knobs, Meters" ? 1 : 0, 1);
            P.eq("ask.turn_went_on", lastText(st, pg::ChatEntry::Kind::assistant) == "A warm pad, then." ? 1 : 0, 1);
        }
        // Answered by a message instead.
        script->add(fake::Response::ok(fake::Sse().start().tool("toolu_a4", "ask_user", one).end("tool_use")));
        agent.send("now a bass");
        agent.waitIdle();
        P.eq("ask.waits_again", agent.chatState().asking ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Mono, then.").end()));
        const int typedAt = script->postCount();
        agent.send("a mono one, please");
        agent.waitIdle();
        {
            const juce::Array<juce::var> m = messagesOf(script->body(typedAt));
            const juce::Array<juce::var> c = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            P.eq("ask.typed_result", c.size() >= 2 && str(c[0], "type") == "tool_result" && str(c[0], "tool_use_id") == "toolu_a4"
                                         && has(str(c[0], "content"), "did not choose from the options")
                                         && str(c[1], "text") == "a mono one, please" ? 1 : 0, 1);
            const pg::ChatState st = agent.chatState();
            const pg::ChatEntry* q = lastQuestion(st);
            P.eq("ask.typed_entry", !st.asking && q != nullptr && !q->open && q->typed ? 1 : 0, 1);
        }
        // A question of one option: refused in its result; nothing waits.
        const juce::var bad = input(
            { { "questions", juce::Array<juce::var>{ input({ { "question", "Sure?" },
                                                             { "options", juce::Array<juce::var>{ option("Yes", "") } } }) } } });
        script->add(fake::Response::ok(fake::Sse().start().tool("toolu_a5", "ask_user", bad).end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Building it.").end()));
        const int badAt = script->postCount();
        const std::size_t questionsBefore = [&] {
            std::size_t n = 0;
            for (const pg::ChatEntry& e : agent.chatState().entries)
                n += e.kind == pg::ChatEntry::Kind::question ? 1 : 0;
            return n;
        }();
        agent.send("go on");
        agent.waitIdle();
        {
            const juce::Array<juce::var> m = messagesOf(script->body(badAt + 1));
            const juce::Array<juce::var> c = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            P.eq("ask.bad_refused", !c.isEmpty() && static_cast<bool>(c[0].getProperty("is_error", false))
                                        && has(str(c[0], "content"), "needs 2 to 6 options") ? 1 : 0, 1);
            std::size_t n = 0;
            for (const pg::ChatEntry& e : agent.chatState().entries)
                n += e.kind == pg::ChatEntry::Kind::question ? 1 : 0;
            P.eq("ask.bad_asks_nothing", n == questionsBefore && !agent.chatState().asking ? 1 : 0, 1);
        }
        // Its limits count characters, as its schema says, in any script; a header cut never splits one.
        {
            std::string kana25, kana140;
            for (int i = 0; i < 140; ++i)
                (i < 25 ? kana25 : kana140) += "\xE3\x81\x82";   // HIRAGANA A: three bytes
            kana140 += kana25;
            const auto utf = [](const std::string& t) { return juce::String::fromUTF8(t.c_str()); };
            const juce::var wide = input(
                { { "questions",
                    juce::Array<juce::var>{ input({ { "header", utf("Filtercharakter\xC3\xBCs") },   // 17: cut to 16
                                                    { "question", utf(kana140) },                      // 140, 420 bytes
                                                    { "options", juce::Array<juce::var>{ input({ { "label", utf(kana25) } }),
                                                                                         option("Nein", "") } } }) } } });
            // Its JSON with the characters escaped, as the scripted stream sends it in pieces of a few bytes.
            std::string json = claude::toJson(wide);
            const std::pair<std::string, std::string> escapes[] = { { "\xE3\x81\x82", "\\u3042" }, { "\xC3\xBC", "\\u00fc" } };
            for (const auto& [from, to] : escapes)
                for (std::size_t at = json.find(from); at != std::string::npos; at = json.find(from, at + to.size()))
                    json.replace(at, from.size(), to);
            script->add(fake::Response::ok(fake::Sse().start().toolUse("toolu_a6", "ask_user", json).end("tool_use")));
            agent.send("auf Deutsch");
            agent.waitIdle();
            const pg::ChatState st = agent.chatState();
            const pg::ChatEntry* q = lastQuestion(st);
            P.eq("ask.characters_taken", st.asking && q != nullptr && q->questions.size() == 1
                                             && q->questions[0].question == kana140 && q->questions[0].options.size() == 2
                                             && q->questions[0].options[0].label == kana25 ? 1 : 0, 1);
            P.eq("ask.header_cut_whole", q != nullptr && !q->questions.empty()
                                             && q->questions[0].header == "Filtercharakter\xC3\xBC" ? 1 : 0, 1);
            script->add(fake::Response::ok(fake::Sse().start().text("Gut.").end()));
            agent.send("egal");
            agent.waitIdle();
        }
    }

    // ---- PICTURES ------------------------------------------------------------------------------------------------------
    {
        const juce::File dir(juce::String(probe::outPath("chat-pictures")));
        dir.deleteRecursively();
        dir.createDirectory();
        const auto save = [&](const juce::Image& img, const char* name, bool png) {
            const juce::File f = dir.getChildFile(name);
            juce::FileOutputStream out(f);
            if (png)
                juce::PNGImageFormat().writeImageToStream(img, out);
            else
                juce::JPEGImageFormat().writeImageToStream(img, out);
            out.flush();
            return f.getFullPathName().toStdString();
        };
        juce::Image clear(juce::Image::ARGB, 64, 48, true);
        {
            juce::Graphics g(clear);
            g.setColour(juce::Colour(0x80ff6020));
            g.fillEllipse(4.0f, 4.0f, 56.0f, 40.0f);
        }
        juce::Image wide(juce::Image::RGB, 2400, 1200, true);
        {
            juce::Graphics g(wide);
            g.setGradientFill(juce::ColourGradient(juce::Colours::darkslategrey, 0.0f, 0.0f, juce::Colours::orange, 2400.0f, 1200.0f, false));
            g.fillAll();
        }
        const std::string png = save(clear, "knob.png", true), jpeg = save(wide, "panel.jpg", false);
        const juce::File txt = dir.getChildFile("notes.txt"), broken = dir.getChildFile("broken.png");
        txt.replaceWithText("not a picture");
        broken.replaceWithText("not a PNG either");
        const auto notes = [&] {
            std::string all;
            for (const pg::ChatEntry& e : agent.chatState().entries)
                if (e.kind == pg::ChatEntry::Kind::note)
                    all += e.text + "\n";
            return all;
        };
        agent.attach({ png, jpeg, txt.getFullPathName().toStdString(), broken.getFullPathName().toStdString() });
        agent.waitIdle();
        {
            const pg::ChatState st = agent.chatState();
            P.eq("pictures.attached", static_cast<int64_t>(st.attached.size()), 2);
            P.eq("pictures.read", st.attaching, 0);
            P.eq("pictures.text_refused", has(notes(), "notes.txt is not a picture") ? 1 : 0, 1);
            P.eq("pictures.broken_refused", has(notes(), "broken.png is not a picture this plugin can read") ? 1 : 0, 1);
            const pg::ChatPicturePtr* kn = nullptr;
            const pg::ChatPicturePtr* pn = nullptr;
            for (const pg::ChatPicturePtr& p : st.attached)
                (p->name == "knob.png" ? kn : pn) = &p;
            P.eq("pictures.png_size", kn != nullptr && (*kn)->width == 64 && (*kn)->height == 48 && (*kn)->thumbWidth == 64
                                          && (*kn)->thumb.size() == 64u * 48u * 4u ? 1 : 0, 1);
            P.eq("pictures.jpeg_scaled", pn != nullptr && (*pn)->width == 1568 && (*pn)->height == 784 ? 1 : 0, 1);
            P.eq("pictures.jpeg_thumb", pn != nullptr && (*pn)->thumbWidth == 320 && (*pn)->thumbHeight == 160
                                            && (*pn)->thumb.size() == 320u * 160u * 4u && !(*pn)->thumbData.empty() ? 1 : 0, 1);
            P.eq("pictures.ids", st.attached.size() == 2 && st.attached[0]->id != st.attached[1]->id && st.attached[0]->id != 0 ? 1 : 0, 1);
            // detach: taken back; attached again, it is last.
            agent.detach(st.attached[0]->id);
            P.eq("pictures.detach", static_cast<int64_t>(agent.chatState().attached.size()), 1);
            agent.attach({ st.attached[0]->name == "knob.png" ? png : jpeg });
            agent.waitIdle();
        }
        script->add(fake::Response::ok(fake::Sse().start().text("A panel like those, then.").end()));
        const int at = script->postCount();
        agent.send("a panel like these");
        agent.waitIdle();
        {
            const juce::Array<juce::var> m = messagesOf(script->body(at));
            const juce::Array<juce::var> c = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            int images = 0, textAt = -1, lastImage = -1;
            std::string jpegData;
            for (int i = 0; i < c.size(); ++i)
            {
                if (str(c[i], "type") == "image")
                {
                    ++images;
                    lastImage = i;
                    const juce::var src = c[i].getProperty("source", {});
                    if (str(src, "media_type") == "image/jpeg" && str(src, "type") == "base64")
                        jpegData = str(src, "data");
                }
                if (str(c[i], "type") == "text" && str(c[i], "text") == "a panel like these" && textAt < 0)
                    textAt = i;
            }
            P.eq("pictures.blocks", images, 2);
            P.eq("pictures.before_words", textAt > lastImage && lastImage >= 0 ? 1 : 0, 1);
            juce::MemoryOutputStream bytes;
            juce::Image sent;
            if (juce::Base64::convertFromBase64(bytes, juce::String(jpegData)))
            {
                juce::MemoryInputStream in(bytes.getData(), bytes.getDataSize(), false);
                sent = juce::ImageFileFormat::loadFrom(in);
            }
            P.eq("pictures.jpeg_sent", sent.isValid() && sent.getWidth() == 1568 && sent.getHeight() == 784 ? 1 : 0, 1);
            const pg::ChatState st = agent.chatState();
            const pg::ChatEntry* user = nullptr;
            for (const pg::ChatEntry& e : st.entries)
                if (e.kind == pg::ChatEntry::Kind::user)
                    user = &e;
            P.eq("pictures.entry", user != nullptr && user->pictures.size() == 2 && user->text == "a panel like these" ? 1 : 0, 1);
            P.eq("pictures.box_empty", st.attached.empty() ? 1 : 0, 1);
        }
        // Files of a few hundred bytes whose headers say 20,000 x 6,000 pixels (120 megapixels, past kMaxPixels): a PNG
        // (its IHDR, a CRC that holds), a JPEG (an APP0 and a DQT before its SOF0) and a GIF (an extension before its
        // image descriptor), each refused by its header's size before any decoder sees it; a picture of 4000 x 3000 is
        // taken as before.
        {
            const auto crc32 = [](const std::string& bytes) {
                uint32_t c = 0xffffffffu;
                for (const char ch : bytes)
                {
                    c ^= static_cast<uint8_t>(ch);
                    for (int k = 0; k < 8; ++k)
                        c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
                }
                return c ^ 0xffffffffu;
            };
            const auto be32 = [](uint32_t v) {
                return std::string{ static_cast<char>(v >> 24), static_cast<char>(v >> 16), static_cast<char>(v >> 8), static_cast<char>(v) };
            };
            const auto chunk = [&](const std::string& type, const std::string& data) {
                return be32(static_cast<uint32_t>(data.size())) + type + data + be32(crc32(type + data));
            };
            const auto write = [&](const char* name, const std::string& bytes) {
                const juce::File f = dir.getChildFile(name);
                f.replaceWithData(bytes.data(), bytes.size());
                return f.getFullPathName().toStdString();
            };
            const uint32_t w = 20000, h = 6000;
            const std::string hugePng = write("huge.png", std::string("\x89PNG\r\n\x1a\n", 8)
                                                              + chunk("IHDR", be32(w) + be32(h) + std::string("\x08\x02\x00\x00\x00", 5))
                                                              + chunk("IDAT", std::string("\x78\x9c\x63\x00\x00\x00\x01\x00\x01", 9))
                                                              + chunk("IEND", ""));
            std::string tiny("\xff\xd8", 2);
            tiny += std::string("\xff\xe0\x00\x10JFIF\x00\x01\x01\x00\x00\x01\x00\x01\x00\x00", 18);
            tiny += std::string("\xff\xdb\x00\x43\x00", 5) + std::string(64, '\x01');
            tiny += std::string("\xff\xc0\x00\x0b\x08", 5) + std::string{ static_cast<char>(h >> 8), static_cast<char>(h & 0xff),
                                                                          static_cast<char>(w >> 8), static_cast<char>(w & 0xff) }
                  + std::string("\x01\x01\x11\x00", 4);
            tiny += std::string("\xff\xda\x00\x08\x01\x01\x00\x00\x3f\x00\x00\x00\xff\xd9", 14);
            const std::string hugeJpeg = write("huge.jpg", tiny);
            std::string gif = "GIF89a";
            gif += std::string{ static_cast<char>(16), 0, static_cast<char>(16), 0, static_cast<char>(0x80), 0, 0 };   // a small screen
            gif += std::string("\x00\x00\x00\xff\xff\xff", 6);
            gif += std::string("\x21\xf9\x04\x00\x00\x00\x00\x00", 8);                                               // an extension
            gif += std::string{ ',', 0, 0, 0, 0, static_cast<char>(w & 0xff), static_cast<char>(w >> 8),
                                static_cast<char>(h & 0xff), static_cast<char>(h >> 8), 0 };
            gif += std::string("\x02\x02\x44\x01\x00;", 6);
            const std::string hugeGif = write("huge.gif", gif);
            juce::Image large(juce::Image::RGB, 4000, 3000, true);
            {
                juce::Graphics g(large);
                g.fillAll(juce::Colours::darkslategrey);
            }
            const std::string honest = save(large, "large.png", true);
            std::printf("huge pictures: %zu, %zu and %zu bytes\n", static_cast<std::size_t>(juce::File(hugePng).getSize()),
                        static_cast<std::size_t>(juce::File(hugeJpeg).getSize()), static_cast<std::size_t>(juce::File(hugeGif).getSize()));
            const std::size_t decodesBefore = pg::chatimages::decodes();
            agent.attach({ hugePng, hugeJpeg, hugeGif });
            agent.waitIdle();
            const std::size_t decodesAfter = pg::chatimages::decodes();
            const std::string said = notes();
            const auto refused = [&](const char* name) {
                return has(said, std::string(name) + " is 20000 x 6000 pixels: a picture of more than 100 megapixels is not read") ? 1 : 0;
            };
            P.eq("pictures.huge_png_refused", refused("huge.png"), 1);
            P.eq("pictures.huge_jpeg_refused", refused("huge.jpg"), 1);
            P.eq("pictures.huge_gif_refused", refused("huge.gif"), 1);
            P.eq("pictures.huge_none_taken", agent.chatState().attached.empty() ? 1 : 0, 1);
            P.eq("pictures.huge_not_decoded", static_cast<int64_t>(decodesAfter - decodesBefore), 0);
            // Read as the decoders read them. A GIF whose graphic control extension starts with a block of size 0: JUCE's
            // loader reads on through the blocks after it (one holding a 1 x 1 image descriptor's bytes), and sizes the
            // picture by the descriptor after them, 65,535 x 65,535. A JPEG whose APP0 says a length of 0 (libjpeg
            // takes it as 2 and goes on to a SOF of 20,000 x 6,000). Both refused, nothing decoded.
            std::string trick = "GIF89a";
            trick += std::string("\x0a\x00\x0a\x00\x00\x00\x00", 7);                                    // a 10 x 10 screen
            trick += std::string("\x21\xf9\x00", 3);                                                    // a block of 0 first
            trick += std::string("\x0b\x2c\x00\x00\x00\x00\x01\x00\x01\x00\x00\x00", 12) + std::string(1, '\0');
            trick += std::string("\x2c\x00\x00\x00\x00\xff\xff\xff\xff\x00", 10);
            trick += std::string("\x02\x02\x44\x01\x00;", 6);
            const std::string trickGif = write("trick.gif", trick);
            std::string shortApp("\xff\xd8\xff\xe0\x00\x00", 6);
            shortApp += std::string("\xff\xc0\x00\x0b\x08", 5) + std::string{ static_cast<char>(h >> 8), static_cast<char>(h & 0xff),
                                                                              static_cast<char>(w >> 8), static_cast<char>(w & 0xff) }
                      + std::string("\x01\x01\x11\x00", 4) + std::string("\xff\xd9", 2);
            const std::string shortJpeg = write("short.jpg", shortApp);
            const std::size_t trickBefore = pg::chatimages::decodes();
            agent.attach({ trickGif, shortJpeg });
            agent.waitIdle();
            const std::string tricked = notes();
            P.eq("pictures.gif_extension_walk_refused", has(tricked, "trick.gif is 65535 x 65535 pixels: a picture of more than 100 megapixels") ? 1 : 0, 1);
            P.eq("pictures.jpeg_short_length_refused", has(tricked, "short.jpg is not a picture this plugin can read (its JPEG header does not say its size)") ? 1 : 0, 1);
            P.eq("pictures.tricks_not_decoded", static_cast<int64_t>(pg::chatimages::decodes() - trickBefore), 0);
            P.eq("pictures.tricks_none_taken", agent.chatState().attached.empty() ? 1 : 0, 1);
            // A well-formed GIF with a graphic control extension (a transparent colour), and a JPEG with an APP1 segment
            // beside JUCE's APP0: taken.
            std::string small = "GIF89a";
            small += std::string("\x01\x00\x01\x00\x80\x00\x00", 7) + std::string("\x00\x00\x00\xff\xff\xff", 6);
            small += std::string("\x21\xf9\x04\x01\x00\x00\x00\x00", 8);
            small += std::string("\x2c\x00\x00\x00\x00\x01\x00\x01\x00\x00", 10) + std::string("\x02\x02\x44\x01\x00;", 6);
            const std::string smallGif = write("dot.gif", small);
            juce::MemoryOutputStream encoded;
            juce::JPEGImageFormat().writeImageToStream(clear.convertedToFormat(juce::Image::RGB), encoded);
            const auto* e = static_cast<const char*>(encoded.getData());
            std::string withApp1(e, 2);
            withApp1 += std::string("\xff\xe1\x00\x10" "Exif\x00\x00" "MM\x00\x2a\x00\x00\x00\x08", 18);
            withApp1 += std::string(e + 2, encoded.getDataSize() - 2);
            const std::string app1Jpeg = write("app1.jpg", withApp1);
            agent.attach({ smallGif, app1Jpeg });
            agent.waitIdle();
            {
                const pg::ChatState st = agent.chatState();
                bool dotTaken = false, app1Taken = false;
                for (const pg::ChatPicturePtr& p : st.attached)
                {
                    dotTaken = dotTaken || (p->name == "dot.gif" && p->width == 1 && p->height == 1);
                    app1Taken = app1Taken || (p->name == "app1.jpg" && p->width == 64 && p->height == 48);
                }
                P.eq("pictures.gif_with_extension_taken", dotTaken ? 1 : 0, 1);
                P.eq("pictures.jpeg_with_app1_taken", app1Taken ? 1 : 0, 1);
                for (const pg::ChatPicturePtr& p : st.attached)
                    agent.detach(p->id);
            }
            agent.attach({ honest });
            agent.waitIdle();
            const pg::ChatState st = agent.chatState();
            P.eq("pictures.large_taken", st.attached.size() == 1 && st.attached[0]->width == 1568 && st.attached[0]->height == 1176 ? 1 : 0, 1);
            for (const pg::ChatPicturePtr& p : st.attached)
                agent.detach(p->id);
        }
        // The decoders of a JPEG and a GIF off macOS (PictureDecode.h), over the pictures of common/PictureFiles.h and one
        // JUCE writes.
#if defined(__APPLE__)
        for (const char* row : { "pictures.whole_as_juce", "pictures.cut_short_opened", "pictures.cut_short_as_far",
                                 "pictures.damaged_read_or_refused", "pictures.damaged_read", "pictures.scans_capped" })
            probe::skip(P, row, "macOS reads a JPEG and a GIF with ImageIO, not with PictureDecode.h's decoders");
#else
        {
            struct Read
            {
                bool taken = false;
                int width = 0, height = 0;
                std::vector<uint8_t> rgba;                           // its pixels: its thumbnail, when that is no smaller
                bool operator==(const Read&) const = default;
            };
            const auto read = [](const std::vector<uint8_t>& bytes) {
                Read r;
                if (const pg::chatimages::Prepared p = pg::chatimages::fromBytes(bytes, "a picture"); p.why.empty() && p.picture != nullptr)
                {
                    const pg::ChatPicture& c = *p.picture;
                    r = { true, c.width, c.height, {} };
                    if (c.thumbWidth == c.width && c.thumbHeight == c.height)
                        r.rgba = c.thumb;
                }
                return r;
            };
            std::vector<std::vector<uint8_t>> files;
            const auto add = [&files](const juce::MemoryOutputStream& m) {
                const auto* d = static_cast<const uint8_t*>(m.getData());
                files.push_back({ d, d + m.getDataSize() });
            };
            for (const char* base64 : probe::kPictureFiles)
            {
                juce::MemoryOutputStream m;
                juce::Base64::convertFromBase64(m, base64);
                add(m);
            }
            juce::MemoryOutputStream written;
            juce::JPEGImageFormat().writeImageToStream(clear.convertedToFormat(juce::Image::RGB), written);
            add(written);
            std::vector<Read> whole;
            for (const std::vector<uint8_t>& f : files)
                whole.push_back(read(f));
            int alike = 0;
            for (std::size_t k = 0; k < files.size(); ++k)
            {
                const juce::Image img = juce::ImageFileFormat::loadFrom(files[k].data(), files[k].size());
                bool same = img.isValid() && whole[k].taken && img.getWidth() == whole[k].width && img.getHeight() == whole[k].height
                         && whole[k].rgba.size() == static_cast<std::size_t>(img.getWidth() * img.getHeight()) * 4u;
                for (int i = 0; same && i < img.getWidth() * img.getHeight(); ++i)
                {
                    const juce::Colour c = img.getPixelAt(i % img.getWidth(), i / img.getWidth());
                    const uint8_t* q = whole[k].rgba.data() + static_cast<std::size_t>(i) * 4u;
                    same = q[0] == c.getRed() && q[1] == c.getGreen() && q[2] == c.getBlue() && q[3] == c.getAlpha();
                }
                alike += same ? 1 : 0;
            }
            P.eq("pictures.whole_as_juce", alike, static_cast<int>(files.size()));
            // Cut short, their last 30 bytes missing: each opens at its size, and the ones read row by row (the GIF, the
            // JPEG JUCE wrote) with their first eight rows as they are whole.
            int opened = 0, asFar = 0;
            for (std::size_t k = 0; k < files.size(); ++k)
            {
                std::vector<uint8_t> cut = files[k];
                cut.resize(cut.size() - 30);
                const Read r = read(cut);
                opened += r.taken && r.width == whole[k].width && r.height == whole[k].height ? 1 : 0;
                const std::size_t rows = static_cast<std::size_t>(whole[k].width) * 4u * 8u;
                if (k + 2 >= files.size())
                    asFar += r.rgba.size() > rows && std::equal(r.rgba.begin(), r.rgba.begin() + static_cast<std::ptrdiff_t>(rows), whole[k].rgba.begin()) ? 1 : 0;
            }
            P.eq("pictures.cut_short_opened", opened, static_cast<int>(files.size()));
            P.eq("pictures.cut_short_as_far", asFar, 2);
            // Damaged: one byte changed at a time (a fixed seed), cut at every eleventh byte, a GIF's size of a code by
            // every value. Each is read or refused, and gives the same pixels again (none of them memory as it was).
            std::mt19937 rng(20261223);
            int tried = 0, taken = 0, again = 0;
            const auto damaged = [&](const std::vector<uint8_t>& bytes) {
                const Read r = read(bytes);
                ++tried;
                taken += r.taken ? 1 : 0;
                again += read(bytes) == r ? 1 : 0;
            };
            for (const std::vector<uint8_t>& bytes : files)
            {
                for (int k = 0; k < 70; ++k)
                {
                    std::vector<uint8_t> d = bytes;
                    d[rng() % d.size()] = static_cast<uint8_t>(rng());
                    damaged(d);
                }
                for (std::size_t size = 1; size < bytes.size(); size += 11)
                    damaged({ bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(size) });
            }
            for (int size = 0; size < 256; ++size)
            {
                std::vector<uint8_t> d = files[files.size() - 2];
                d[13 + 3 * (std::size_t{ 2 } << (d[10] & 7)) + 10] = static_cast<uint8_t>(size);
                damaged(d);
            }
            std::printf("damaged pictures: %d tried, %d read\n", tried, taken);
            P.eq("pictures.damaged_read_or_refused", again, tried);
            P.in("pictures.damaged_read", taken, 100, tried - 100);
            // A progressive JPEG whose first scan stands in it 100 times more, and 600: the first is read, the second is
            // more scans than any picture has, each a pass over all of it, and refused.
            const auto withScans = [&](int more) {
                std::vector<uint8_t> d = files[2];
                const auto marker = [&](std::size_t from) {              // the next one that ends a scan or begins it
                    while (from + 1 < d.size() && !(d[from] == 0xff && d[from + 1] != 0 && (d[from + 1] < 0xd0 || d[from + 1] > 0xd7)))
                        ++from;
                    return from;
                };
                std::size_t from = 2;
                while (from + 4 < d.size() && d[from + 1] != 0xda)
                    from += 2u + (static_cast<std::size_t>(d[from + 2]) << 8 | d[from + 3]);
                const std::vector<uint8_t> scan(d.begin() + static_cast<std::ptrdiff_t>(from), d.begin() + static_cast<std::ptrdiff_t>(marker(from + 2)));
                std::vector<uint8_t> many(d.begin(), d.begin() + static_cast<std::ptrdiff_t>(from));
                for (int k = 0; k < more; ++k)
                    many.insert(many.end(), scan.begin(), scan.end());
                many.insert(many.end(), d.begin() + static_cast<std::ptrdiff_t>(from), d.end());
                return read(many);
            };
            P.eq("pictures.scans_capped", withScans(100) == whole[2] && !withScans(600).taken ? 1 : 0, 1);
        }
#endif
        // Sent while the pictures are still being read (the reads held on the job thread): the message shows at once,
        // waits for them, then goes with every one read (a file that is no picture refused on the way), none left in
        // the box; a Stop while it waits ends the turn with nothing sent.
        {
            std::atomic<bool> hold{ true };
            agent.setPictureReadHookForTests([&] {
                while (hold.load())
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
            });
            agent.attach({ png, jpeg, broken.getFullPathName().toStdString() });
            script->add(fake::Response::ok(fake::Sse().start().text("Both, then.").end()));
            const int sent = script->postCount();
            agent.send("these too");
            {
                const pg::ChatState st = agent.chatState();
                P.eq("pictures.waits", st.busy && st.attaching == 3 && script->postCount() == sent
                                           && lastText(st, pg::ChatEntry::Kind::user) == "these too" ? 1 : 0, 1);
            }
            hold = false;
            agent.waitIdle();
            const juce::Array<juce::var> m = messagesOf(script->body(sent));
            const juce::Array<juce::var> c = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            int images = 0, textAt = -1, lastImage = -1;
            for (int i = 0; i < c.size(); ++i)
            {
                if (str(c[i], "type") == "image")
                {
                    ++images;
                    lastImage = i;
                }
                if (str(c[i], "type") == "text" && str(c[i], "text") == "these too" && textAt < 0)
                    textAt = i;
            }
            const pg::ChatState st = agent.chatState();
            const pg::ChatEntry* user = nullptr;
            for (const pg::ChatEntry& e : st.entries)
                if (e.kind == pg::ChatEntry::Kind::user)
                    user = &e;
            P.eq("pictures.waited_sent_with", script->postCount() == sent + 1 && images == 2 && textAt > lastImage ? 1 : 0, 1);
            P.eq("pictures.waited_entry", user != nullptr && user->text == "these too" && user->pictures.size() == 2 ? 1 : 0, 1);
            P.eq("pictures.waited_none_left", st.attached.empty() && st.attaching == 0 && !st.busy ? 1 : 0, 1);

            hold = true;
            agent.attach({ png });
            const int stopped = script->postCount();
            agent.send("never mind");
            agent.stop();
            hold = false;
            agent.waitIdle();
            const pg::ChatState after = agent.chatState();
            P.eq("pictures.stop_while_waiting", !after.busy && script->postCount() == stopped
                                                    && lastText(after, pg::ChatEntry::Kind::note) == "Stopped." ? 1 : 0, 1);
            agent.setPictureReadHookForTests(nullptr);
            for (const pg::ChatPicturePtr& pic : after.attached)
                agent.detach(pic->id);
        }
#if defined(__APPLE__)
        // What JUCE cannot read (a TIFF), and a photo stored on its side (EXIF orientation 6): ImageIO reads both,
        // the photo upright, and its bytes do not go as they are.
        {
            const std::string tiff = dir.getChildFile("scan.tiff").getFullPathName().toStdString();
            const std::string side = dir.getChildFile("side.jpg").getFullPathName().toStdString();
            P.eq("pictures.system_written", writeSystemPicture(tiff, "public.tiff", 120, 80, 1)
                                                && writeSystemPicture(side, "public.jpeg", 200, 100, 6) ? 1 : 0, 1);
            agent.attach({ tiff, side });
            agent.waitIdle();
            const pg::ChatState st = agent.chatState();
            const pg::ChatPicturePtr* t = nullptr;
            const pg::ChatPicturePtr* s = nullptr;
            for (const pg::ChatPicturePtr& p : st.attached)
                (p->name == "scan.tiff" ? t : s) = &p;
            P.eq("pictures.tiff", t != nullptr && (*t)->width == 120 && (*t)->height == 80 ? 1 : 0, 1);
            P.eq("pictures.upright", s != nullptr && (*s)->width == 100 && (*s)->height == 200 && (*s)->thumbHeight > (*s)->thumbWidth ? 1 : 0, 1);
            for (const pg::ChatPicturePtr& p : st.attached)
                agent.detach(p->id);
        }
#else
        // JUCE's reader takes PNG, JPEG and GIF alone: a TIFF is refused, its note naming what this build reads, and
        // nothing is attached. (A photo stored on its side is read as stored: no EXIF orientation without ImageIO.)
        {
            const juce::File tiff = dir.getChildFile("scan.tiff");
            const std::vector<uint8_t> bytes = tiffOf(120, 80);
            P.eq("pictures.tiff_written", tiff.replaceWithData(bytes.data(), bytes.size()) ? 1 : 0, 1);
            const std::size_t attachedBefore = agent.chatState().attached.size();
            agent.attach({ tiff.getFullPathName().toStdString() });
            agent.waitIdle();
            P.eq("pictures.tiff_refused", agent.chatState().attached.size() == attachedBefore
                                              && has(notes(), "scan.tiff is not a picture this plugin can read (PNG, JPEG or GIF).") ? 1 : 0, 1);
            probe::skip(P, "pictures.upright",
                        "macOS only: ImageIO turns a photo upright by its EXIF orientation, JUCE's reader keeps it as stored");
        }
#endif
        // Pictures alone.
        agent.attach({ png });
        agent.waitIdle();
        script->add(fake::Response::ok(fake::Sse().start().text("A knob.").end()));
        const int alone = script->postCount();
        agent.send("");
        agent.waitIdle();
        {
            const juce::Array<juce::var> m = messagesOf(script->body(alone));
            const juce::Array<juce::var> c = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            bool image = false, emptyText = false;
            for (const juce::var& b : c)
            {
                image = image || str(b, "type") == "image";
                emptyText = emptyText || (str(b, "type") == "text" && str(b, "text").empty());
            }
            P.eq("pictures.alone", script->postCount() == alone + 1 && image && !emptyText ? 1 : 0, 1);
        }
        // Alone and refused as it is read: nothing goes, and the next message carries the state that one would have.
        {
            agent.newChat();
            std::atomic<bool> hold{ true };
            agent.setPictureReadHookForTests([&] {
                while (hold.load())
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
            });
            agent.attach({ broken.getFullPathName().toStdString() });
            const int refusedAt = script->postCount();
            agent.send("");
            hold = false;
            agent.waitIdle();
            agent.setPictureReadHookForTests(nullptr);
            const bool none = script->postCount() == refusedAt;
            script->add(fake::Response::ok(fake::Sse().start().text("Hello.").end()));
            agent.send("hello");
            agent.waitIdle();
            const juce::Array<juce::var> m = messagesOf(script->body(refusedAt));
            P.eq("pictures.refused_alone_keeps_state", none && m.size() == 1 && says(m[0], "<plugin_state>") && says(m[0], "<file name=\"program.fm\">") ? 1 : 0, 1);
            agent.attach({ png, jpeg });
            agent.waitIdle();
            script->add(fake::Response::ok(fake::Sse().start().text("These.").end()));
            agent.send("these");
            agent.waitIdle();
        }
        // Six a message.
        agent.attach({ png, png, png, png, png, png, png });
        agent.waitIdle();
        P.eq("pictures.six", static_cast<int64_t>(agent.chatState().attached.size()), 6);
        P.eq("pictures.six_note", has(notes(), "A message takes 6 pictures at most") ? 1 : 0, 1);
        // The session keeps the thumbnails.
        {
            const std::string saved = agent.saveState();
            pg::Processor other;
            other.chatAgent().loadState(saved);
            const pg::ChatState st = other.chatAgent().chatState();
            const pg::ChatEntry* user = nullptr;
            for (const pg::ChatEntry& e : st.entries)
                if (e.kind == pg::ChatEntry::Kind::user && e.pictures.size() == 2)
                    user = &e;
            bool thumbs = user != nullptr;
            if (user != nullptr)
                for (const pg::ChatPicturePtr& p : user->pictures)
                    thumbs = thumbs && p->thumbWidth > 0 && p->thumb.size() == static_cast<std::size_t>(p->thumbWidth * p->thumbHeight * 4)
                          && (p->name == "knob.png" || p->name == "panel.jpg");
            P.eq("pictures.session_thumbs", thumbs ? 1 : 0, 1);
            P.eq("pictures.session_unsent_dropped", st.attached.empty() ? 1 : 0, 1);
            // A thumbnail's header is read before it is decoded: one of 12,000 x 12,000 (no decode, no pixels, its bytes
            // not kept) beside a sound's of 480 x 343.
            const auto thumb = [](const juce::Image& img) {
                juce::MemoryOutputStream out;
                juce::PNGImageFormat().writeImageToStream(img, out);
                return std::string(static_cast<const char*>(out.getData()), out.getDataSize());
            };
            std::string big = thumb(juce::Image(juce::Image::RGB, 4, 4, true));
            big[18] = big[22] = 0x2e;                          // the IHDR's width and height: 0x00002ee0
            big[19] = big[23] = static_cast<char>(0xe0);
            const std::string sound = thumb(juce::Image(juce::Image::RGB, 480, 343, true));
            juce::Array<juce::var> pictures;
            for (const std::string& bytes : { big, sound })
                pictures.add(input({ { "n", "a.png" }, { "w", 1120 }, { "h", 800 }, { "m", "image/png" },
                                     { "d", juce::Base64::toBase64(bytes.data(), bytes.size()) } }));
            const juce::var entry = input({ { "k", "tool" }, { "t", "looked" }, { "p", pictures } });
            const std::size_t decodes = pg::chatimages::decodes();
            other.chatAgent().loadState(claude::toJson(input({ { "version", 1 }, { "messages", juce::Array<juce::var>() },
                                                               { "entries", juce::Array<juce::var>{ entry } } })));
            const pg::ChatState loaded = other.chatAgent().chatState();
            const std::vector<pg::ChatPicturePtr> ps = loaded.entries.empty() ? std::vector<pg::ChatPicturePtr>{} : loaded.entries[0].pictures;
            P.eq("pictures.thumb_header_first", ps.size() == 2 && ps[0]->thumb.empty() && ps[0]->thumbData.empty() && ps[1]->thumbWidth == 480
                                                    && ps[1]->thumb.size() == 480u * 343u * 4u && pg::chatimages::decodes() - decodes == 1 ? 1 : 0, 1);
        }
        agent.newChat();
        P.eq("pictures.new_chat_drops", agent.chatState().attached.empty() ? 1 : 0, 1);
    }

    // ---- WEB -----------------------------------------------------------------------------------------------------------
    {
        agent.setModel("claude-opus-5-5");
        agent.setFast(false);
        const auto toolsOf = [&](int post) { return arr(claude::parseJson(script->body(post)).getProperty("tools", {})); };
        const auto webTool = [&](int post, const char* name) -> juce::var {
            for (const juce::var& t : toolsOf(post))
                if (str(t, "name") == name && str(t, "type").rfind(name, 0) == 0)
                    return t;
            return {};
        };
        P.eq("web.off_at_first", agent.chatState().web ? 0 : 1, 1);
        // A turn with thinking, without the web tools.
        script->add(fake::Response::ok(fake::Sse().start().thinking("Plain.", "sig-web").text("Hi.").end()));
        int at = script->postCount();
        agent.send("hello");
        agent.waitIdle();
        P.eq("web.off_no_tools", toolsOf(at).size() == 23 && webTool(at, "web_search").isVoid() ? 1 : 0, 1);
        agent.setWeb(true);
        P.eq("web.on", agent.chatState().web ? 1 : 0, 1);
        const juce::var result = input({ { "type", "web_search_tool_result" },
                                         { "tool_use_id", "srvtoolu_w1" },
                                         { "content", juce::Array<juce::var>{ input({ { "type", "web_search_result" },
                                                                                      { "url", "https://www.ti.com/lit/ds/symlink/lm13700.pdf" },
                                                                                      { "title", "LM13700 Dual OTA" },
                                                                                      { "encrypted_content", "ENC-RESULT-1" },
                                                                                      { "page_age", "2024" } }) } } });
        const juce::var fetched = input({ { "type", "web_fetch_tool_result" },
                                          { "tool_use_id", "srvtoolu_w2" },
                                          { "content", input({ { "type", "web_fetch_result" },
                                                               { "url", "https://www.ti.com/lit/ds/symlink/lm13700.pdf" },
                                                               { "content", input({ { "type", "document" },
                                                                                    { "source", input({ { "type", "text" },
                                                                                                        { "media_type", "text/plain" },
                                                                                                        { "data", "The LM13700 ..." } }) } }) },
                                                               { "retrieved_at", "2026-10-26T10:00:00Z" } }) } });
        const juce::Array<juce::var> citations{ input({ { "type", "web_search_result_location" },
                                                        { "url", "https://www.ti.com/lit/ds/symlink/lm13700.pdf" },
                                                        { "title", "LM13700 Dual OTA" },
                                                        { "encrypted_index", "ENC-INDEX-1" },
                                                        { "cited_text", "transconductance amplifiers" } }) };
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .text("Looking it up.")
                                           .serverTool("srvtoolu_w1", "web_search", input({ { "query", "LM13700 datasheet" } }))
                                           .whole(result)
                                           .serverTool("srvtoolu_w2", "web_fetch", input({ { "url", "https://www.ti.com/lit/ds/symlink/lm13700.pdf" } }))
                                           .whole(fetched)
                                           .cited("Its gm is set by the bias current.", citations)
                                           .serverUse(1, 1)
                                           .end()));
        at = script->postCount();
        agent.send("what does the LM13700 data sheet say?");
        agent.waitIdle();
        {
            const juce::var search = webTool(at, "web_search"), fetch = webTool(at, "web_fetch");
            P.eq("web.tools", toolsOf(at).size() == 25 && str(search, "type") == "web_search_20260209"
                                  && static_cast<int>(search.getProperty("max_uses", 0)) == 5
                                  && str(fetch, "type") == "web_fetch_20260209"
                                  && static_cast<int>(fetch.getProperty("max_content_tokens", 0)) > 0
                                  && static_cast<bool>(fetch.getProperty("citations", {}).getProperty("enabled", false))
                                  && search.getProperty("allowed_callers", {}).isVoid() ? 1 : 0, 1);
            P.eq("web.thinking_dropped", has(script->body(at), "sig-web") ? 0 : 1, 1);
            const pg::ChatState st = agent.chatState();
            bool searched = false, read = false;
            for (const pg::ChatEntry& e : st.entries)
            {
                searched = searched || (e.kind == pg::ChatEntry::Kind::tool && e.text == "Searched the web: LM13700 datasheet");
                read = read || (e.kind == pg::ChatEntry::Kind::tool && e.text == "Read https://www.ti.com/lit/ds/symlink/lm13700.pdf");
            }
            P.eq("web.rows", searched && read ? 1 : 0, 1);
            const std::string answer = lastText(st, pg::ChatEntry::Kind::assistant);
            P.eq("web.sources", has(answer, "Its gm is set by the bias current.")
                                    && has(answer, "**Sources**\n1. LM13700 Dual OTA -- https://www.ti.com/lit/ds/symlink/lm13700.pdf") ? 1 : 0, 1);
            P.eq("web.footer", has(st.usage, "1 search") ? 1 : 0, 1);
        }
        // The blocks go back as they came.
        script->add(fake::Response::ok(fake::Sse().start().text("Yes.").end()));
        at = script->postCount();
        agent.send("thanks");
        agent.waitIdle();
        {
            const juce::Array<juce::var> m = messagesOf(script->body(at));
            juce::var reply;
            for (const juce::var& msg : m)
                if (str(msg, "role") == "assistant" && has(claude::toJson(msg), "srvtoolu_w1"))
                    reply = msg;
            const std::string json = claude::toJson(reply);
            P.eq("web.history_blocks", has(json, "\"server_tool_use\"") && has(json, "\"web_search_tool_result\"")
                                           && has(json, "\"web_fetch_tool_result\"") && has(json, "LM13700 datasheet") ? 1 : 0, 1);
            P.eq("web.history_encrypted", has(json, "ENC-RESULT-1") && has(json, "ENC-INDEX-1") ? 1 : 0, 1);
        }
        // pause_turn: the reply goes back as it is, with nothing after it.
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .serverTool("srvtoolu_w3", "web_search", input({ { "query", "OTA filter" } }))
                                           .end("pause_turn")));
        script->add(fake::Response::ok(fake::Sse().start().text("Done searching.").end()));
        at = script->postCount();
        agent.send("search more");
        agent.waitIdle();
        {
            const juce::Array<juce::var> m = messagesOf(script->body(at + 1));
            P.eq("web.pause_goes_on", script->postCount() == at + 2 && !m.isEmpty() && str(m[m.size() - 1], "role") == "assistant"
                                          && has(claude::toJson(m[m.size() - 1]), "srvtoolu_w3") ? 1 : 0, 1);
            P.eq("web.pause_answer", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Done searching." ? 1 : 0, 1);
        }
        // A search left without its result: gone from the request once words follow it (the w3 above, whose reply never
        // came, too), and the history valid; `follow` sends the next message and gives its request's messages.
        const auto follow = [&](const std::string& words) {
            script->add(fake::Response::ok(fake::Sse().start().text("Then.").end()));
            const int p = script->postCount();
            agent.send(words);
            agent.waitIdle();
            return messagesOf(script->body(p));
        };
        const auto gone = [&](const juce::Array<juce::var>& m, const char* id) {
            return serverCallsSettled(m) && filled(m) && !has(claude::toJson(m), id);
        };
        const auto looking = [](const char* id) { return fake::Sse().start().text("Let me look.").serverTool(id, "web_search", input({ { "query", "OTA" } })); };
        P.eq("web.pause_unanswered_goes", gone(follow("and now"), "srvtoolu_w3") ? 1 : 0, 1);
        {
            // A pause, stopped while it went on.
            script->add(fake::Response::ok(looking("srvtoolu_x1").end("pause_turn")));
            fake::Response stall = fake::Response::ok(fake::Sse().start());
            stall.stall = true;
            script->add(stall);
            agent.send("look it up");
            const auto t0 = std::chrono::steady_clock::now();
            while (script->streaming.load() == 0 && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(10))
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            agent.stop();
            agent.waitIdle();
            const juce::Array<juce::var> m = follow("go on");
            P.eq("web.stopped_pause", gone(m, "srvtoolu_x1") && has(claude::toJson(m), "Let me look.") ? 1 : 0, 1);
        }
        {
            // A pause whose continuation failed for good.
            script->add(fake::Response::ok(looking("srvtoolu_x2").end("pause_turn")));
            script->add(fake::Response::failure(400, "invalid_request_error", "Something is wrong"));
            agent.send("look again");
            agent.waitIdle();
            P.eq("web.failed_pause", gone(follow("go on"), "srvtoolu_x2") ? 1 : 0, 1);
        }
        {
            // Cut off inside the search: the plugin's line goes on in the same turn.
            script->add(fake::Response::ok(looking("srvtoolu_x3").end("max_tokens")));
            script->add(fake::Response::ok(fake::Sse().start().text("Going on.").end()));
            const int p = script->postCount();
            agent.send("a long look");
            agent.waitIdle();
            P.eq("web.cut_off_in_search", script->postCount() == p + 2 && gone(messagesOf(script->body(p + 1)), "srvtoolu_x3") ? 1 : 0, 1);
        }
        {
            // Beside a question, answered in the user's own words.
            const juce::var options = juce::Array<juce::var>{ input({ { "label", "Mono" } }), input({ { "label", "Poly" } }) };
            const juce::var ask = input({ { "questions", juce::Array<juce::var>{ input({ { "question", "Mono or poly?" }, { "options", options } }) } } });
            script->add(fake::Response::ok(looking("srvtoolu_x4").tool("toolu_x4", "ask_user", ask).end("tool_use")));
            agent.send("a bass?");
            agent.waitIdle();
            const juce::Array<juce::var> m = follow("either");
            const juce::Array<juce::var> last = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
            P.eq("web.beside_a_question", gone(m, "srvtoolu_x4") && !last.isEmpty() && str(last[0], "tool_use_id") == "toolu_x4"
                                              && says(m[m.size() - 1], "either") ? 1 : 0, 1);
        }
        {
            // Beside a question answered by a click, whose result goes alone: kept for the API to run while the web tools
            // are on; gone with them once they are off.
            const juce::Array<juce::var> options{ input({ { "label", "Mono" } }), input({ { "label", "Poly" } }) };
            const juce::var ask = input({ { "questions", juce::Array<juce::var>{ input({ { "question", "Mono or poly?" }, { "options", options } }) } } });
            const auto clicked = [&](const char* id, const char* call, bool web) {
                script->add(fake::Response::ok(looking(id).tool(call, "ask_user", ask).end("tool_use")));
                agent.send("a lead?");
                agent.waitIdle();
                agent.setWeb(web);
                script->add(fake::Response::ok(fake::Sse().start().text("Mono it is.").end()));
                const int p = script->postCount();
                agent.answer({ "Mono" });
                agent.waitIdle();
                const juce::Array<juce::var> m = messagesOf(script->body(p));
                const juce::Array<juce::var> last = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
                const bool alone = last.size() == 1 && str(last[0], "tool_use_id") == call;
                return script->postCount() == p + 1 && alone && filled(m) && has(claude::toJson(m), id) == web
                    && webTool(p, "web_search").isVoid() != web;
            };
            P.eq("web.beside_a_clicked_question", clicked("srvtoolu_z1", "toolu_z1", true) ? 1 : 0, 1);
            P.eq("web.clicked_with_web_off", clicked("srvtoolu_z2", "toolu_z2", false) ? 1 : 0, 1);
            agent.setWeb(true);
        }
        {
            // Beside a tool that ran as the user pressed Stop.
            agent.mcpCall("write_file", input({ { "name", "web.fm" }, { "content", "// web\n" } }));
            agent.setFileWriteHookForTests([&](int) { agent.stop(); });
            script->add(fake::Response::ok(looking("srvtoolu_x5")
                                               .tool("toolu_x5", "edit_file", input({ { "name", "web.fm" }, { "old_text", "// web" }, { "new_text", "// net" } }))
                                               .end("tool_use")));
            agent.send("edit it");
            agent.waitIdle();
            agent.setFileWriteHookForTests(nullptr);
            P.eq("web.beside_a_stopped_tool", gone(follow("go on"), "srvtoolu_x5") ? 1 : 0, 1);
            agent.mcpCall("delete_file", input({ { "name", "web.fm" } }));
        }
        {
            // Inside a code call that never ended (dynamic filtering): the search it made, answered, goes with it.
            const juce::var caller = input({ { "type", "code_execution_20260120" }, { "tool_id", "srvtoolu_x6" } });
            script->add(fake::Response::ok(fake::Sse()
                                               .start()
                                               .serverTool("srvtoolu_x6", "code_execution", input({ { "code", "search()" } }))
                                               .whole(input({ { "type", "server_tool_use" }, { "id", "srvtoolu_x7" }, { "name", "web_search" },
                                                              { "input", input({ { "query", "OTA" } }) }, { "caller", caller } }))
                                               .whole(input({ { "type", "web_search_tool_result" }, { "tool_use_id", "srvtoolu_x7" },
                                                              { "content", juce::Array<juce::var>() }, { "caller", caller } }))
                                               .end("pause_turn")));
            script->add(fake::Response::failure(400, "invalid_request_error", "Something is wrong"));
            agent.send("filter it");
            agent.waitIdle();
            const juce::Array<juce::var> m = follow("go on");
            P.eq("web.inside_a_code_call", gone(m, "srvtoolu_x6") && !has(claude::toJson(m), "srvtoolu_x7") ? 1 : 0, 1);
        }
        {
            // Beside a tool whose result alone follows: kept, for the API to run, and kept with its result from the next
            // reply when words come. The summary that came with it asks for the state: it waits for that reply.
            const auto resultOf = [](const char* id) {
                return input({ { "type", "web_search_tool_result" }, { "tool_use_id", id }, { "content", juce::Array<juce::var>() } });
            };
            script->add(fake::Response::ok(fake::Sse().start().compaction("The OTA was discussed.")
                                               .serverTool("srvtoolu_x8", "web_search", input({ { "query", "OTA" } }))
                                               .tool("toolu_x8", "get_status", input({}))
                                               .endCompacted(160000, 2500, 3000, 120, "tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().whole(resultOf("srvtoolu_x8")).tool("toolu_x9", "get_status", input({})).end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("Both read.").end()));
            const int p = script->postCount();
            agent.send("status and data sheet");
            agent.waitIdle();
            const juce::Array<juce::var> waits = messagesOf(script->body(p + 1)), after = messagesOf(script->body(p + 2));
            const juce::Array<juce::var> alone = arr(waits.isEmpty() ? juce::var() : waits[waits.size() - 1].getProperty("content", {}));
            P.eq("web.beside_results_alone_kept", script->postCount() == p + 3 && has(claude::toJson(waits), "srvtoolu_x8") && serverCallsSettled(waits)
                                                      && alone.size() == 1 && str(alone[0], "type") == "tool_result" ? 1 : 0, 1);
            P.eq("web.state_after_the_result", !after.isEmpty() && says(after[after.size() - 1], "<plugin_state>") && serverCallsSettled(after) ? 1 : 0, 1);
            const juce::Array<juce::var> m = follow("thanks");
            P.eq("web.late_result_kept", serverCallsSettled(m) && has(claude::toJson(m), "\"id\":\"srvtoolu_x8\"")
                                             && has(claude::toJson(m), "\"tool_use_id\":\"srvtoolu_x8\"") ? 1 : 0, 1);
        }
        {
            // The container the reply's code ran in goes with the turn's later requests, and not with the next turn's.
            script->add(fake::Response::ok(looking("srvtoolu_y1").container("container_1").end("pause_turn")));
            script->add(fake::Response::ok(fake::Sse().start().tool("toolu_y1", "get_status", input({})).end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("Found.").end()));
            const int p = script->postCount();
            agent.send("dig deeper");
            agent.waitIdle();
            (void)follow("enough");
            const auto containerOf = [&](int post) { return str(claude::parseJson(script->body(post)), "container"); };
            P.eq("web.container", script->postCount() == p + 4 && containerOf(p).empty() && containerOf(p + 1) == "container_1"
                                      && containerOf(p + 2) == "container_1" && containerOf(p + 3).empty() ? 1 : 0, 1);
        }
        // A model that cannot filter: the tools again, called directly.
        script->add(fake::Response::failure(400, "invalid_request_error",
                                            "This model does not support programmatic tool calling: set allowed_callers to [\"direct\"]"));
        script->add(fake::Response::ok(fake::Sse().start().text("Direct.").end()));
        at = script->postCount();
        agent.send("again");
        agent.waitIdle();
        {
            const juce::var search = webTool(at + 1, "web_search");
            const juce::Array<juce::var> callers = arr(search.getProperty("allowed_callers", {}));
            P.eq("web.direct", script->postCount() == at + 2 && callers.size() == 1 && callers[0].toString() == "direct" ? 1 : 0, 1);
        }
        // An organisation without web search: the turn goes on without it, and the switch is off.
        script->add(fake::Response::failure(400, "invalid_request_error", "Web search is not enabled for this organization"));
        script->add(fake::Response::ok(fake::Sse().start().text("Without it.").end()));
        at = script->postCount();
        agent.send("once more");
        agent.waitIdle();
        {
            bool note = false;
            for (const pg::ChatEntry& e : agent.chatState().entries)
                note = note || (e.kind == pg::ChatEntry::Kind::note && has(e.text, "Web search is not open to this request"));
            P.eq("web.disabled", script->postCount() == at + 2 && webTool(at + 1, "web_search").isVoid() && note
                                     && !agent.chatState().web ? 1 : 0, 1);
        }
        {
            // Turned away while a search waits, beside a tool and in a paused reply: the request without the tools has no
            // such call, and it never ends in the assistant's message.
            const auto turnedAway = [&](const fake::Sse& reply, const char* id) {
                agent.setWeb(true);
                script->add(fake::Response::ok(reply));
                script->add(fake::Response::failure(400, "invalid_request_error", "Web search is not enabled for this organization"));
                script->add(fake::Response::ok(fake::Sse().start().text("Without it.").end()));
                const int p = script->postCount();
                agent.send("look and tell");
                agent.waitIdle();
                const juce::Array<juce::var> kept = messagesOf(script->body(p + 1)), m = messagesOf(script->body(p + 2));
                return script->postCount() == p + 3 && has(claude::toJson(kept), id) && gone(m, id) && !m.isEmpty()
                    && str(m[m.size() - 1], "role") == "user" && webTool(p + 2, "web_search").isVoid();
            };
            fake::Sse beside = looking("srvtoolu_z3"), paused = looking("srvtoolu_z4");
            P.eq("web.disabled_beside_a_tool", turnedAway(beside.tool("toolu_z3", "get_status", input({})).end("tool_use"), "srvtoolu_z3") ? 1 : 0, 1);
            P.eq("web.disabled_in_a_pause", turnedAway(paused.end("pause_turn"), "srvtoolu_z4") ? 1 : 0, 1);
        }
        agent.newChat();
    }

    // ---- LIBRARY -------------------------------------------------------------------------------------------------------
    {
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_l1", "add_library_file", input({ { "name", "svf.fm" } }))
                                           .tool("toolu_l2", "add_library_file", input({ { "name", "nosuch.fm" } }))
                                           .end("tool_use")));
        script->add(fake::Response::ok(
            fake::Sse().start().tool("toolu_l3", "add_library_file", input({ { "name", "svf.fm" } })).end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Added a filter.").end()));
        const int before = script->postCount();
        agent.send("add a filter");
        agent.waitIdle();
        const pg::LibraryFile* svf = pg::findLibraryFile("svf.fm");
        const pg::Draft d = processor.editorPort().draft();
        bool tab = false;
        for (const pg::SourceFile& f : d.files)
            tab = tab || (f.name == "svf.fm" && svf != nullptr && f.text == svf->source);
        P.eq("library.tab", tab ? 1 : 0, 1);
        // The results: in the request after each tool call.
        const auto results = [&](int post) {
            const juce::Array<juce::var> m = messagesOf(script->body(post));
            return arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
        };
        const juce::Array<juce::var> first = results(before + 1);
        const juce::Array<juce::var> second = results(before + 2);
        const std::string added = first.size() == 2 ? str(first[0], "content") : std::string();
        P.eq("library.result_added", has(added, "Added svf.fm") && svf != nullptr && has(added, svf->source) ? 1 : 0, 1);
        P.eq("library.unknown_error", first.size() == 2 && static_cast<bool>(first[1].getProperty("is_error", false))
                                          && has(str(first[1], "content"), "no file nosuch.fm") && has(str(first[1], "content"), "ladder.fm")
                                          ? 1 : 0, 1);
        P.eq("library.again_there", second.size() == 1 && has(str(second[0], "content"), "has svf.fm already") ? 1 : 0, 1);
        int copies = 0;
        for (const pg::SourceFile& f : d.files)
            copies += f.name == "svf.fm" ? 1 : 0;
        P.eq("library.not_twice", copies, 1);
        bool entry = false;
        for (const pg::ChatEntry& e : agent.chatState().entries)
            entry = entry || (e.kind == pg::ChatEntry::Kind::tool && e.text == "added svf.fm from the library");
        P.eq("library.entry", entry ? 1 : 0, 1);
        // Seen: the next state names it without its text.
        processor.getParameters()[0]->setValueNotifyingHost(0.4f);
        script->add(fake::Response::ok(fake::Sse().start().text("Yes.").end()));
        agent.send("is it there?");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        std::string state;
        for (const auto& b : arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {})))
            if (str(b, "text").rfind("<plugin_state>", 0) == 0)
                state = str(b, "text");
        P.eq("library.seen", has(state, "<file name=\"svf.fm\"") && !has(state, "module Svf") ? 1 : 0, 1);
    }

    // ---- BROKEN --------------------------------------------------------------------------------------------------------
    {
        fake::Response cut = fake::Response::ok(fake::Sse().start().text("Half an answ"));   // no message_stop
        cut.retryAfter = 1;
        script->add(cut);
        script->add(fake::Response::ok(fake::Sse().start().text("A whole answer.").end()));
        const int before = script->postCount();
        agent.send("tell me");
        agent.waitIdle();
        const pg::ChatState st = agent.chatState();
        P.eq("broken.asked_again", script->postCount() - before, 2);
        P.eq("broken.answer_once", lastText(st, pg::ChatEntry::Kind::assistant) == "A whole answer." ? 1 : 0, 1);
        bool half = false;
        for (const pg::ChatEntry& e : st.entries)
            half = half || has(e.text, "Half an answ");
        P.eq("broken.half_taken_back", half ? 0 : 1, 1);
        P.eq("broken.note", has(lastText(st, pg::ChatEntry::Kind::note), "broke off") ? 1 : 0, 1);

        // Stopped in the wait before asking again: what the chat took back stays out of the history too.
        fake::Response cutAgain = fake::Response::ok(fake::Sse().start().text("A second half answ"));
        cutAgain.retryAfter = 30;
        script->add(cutAgain);
        agent.send("tell me more");
        for (int i = 0; i < 5000 && !juce::String(agent.chatState().activity).containsIgnoreCase("retrying"); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        P.eq("broken.waiting", juce::String(agent.chatState().activity).containsIgnoreCase("retrying") ? 1 : 0, 1);
        agent.stop();
        agent.waitIdle();
        const juce::Array<juce::var> m = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        const juce::Array<juce::var> c = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
        P.eq("broken.stopped_in_wait_kept_nothing", !m.isEmpty() && str(m[m.size() - 1], "role") == "assistant" && c.size() == 1
                                                        && str(c[0], "text") == "(stopped by the user)"
                                                        && !has(agent.saveState(), "A second half") ? 1 : 0, 1);
        P.eq("broken.stopped_in_wait_note", lastText(agent.chatState(), pg::ChatEntry::Kind::note) == "Stopped." ? 1 : 0, 1);
        P.eq("broken.stopped_in_wait_alternates", alternates(m) ? 1 : 0, 1);
    }

    // ---- COMPACT -------------------------------------------------------------------------------------------------------
    {
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .compaction("The user built a level control; the dial is at 1.5.")
                                           .text("Carrying on from the summary.")
                                           .endCompacted(160000, 2500, 3000, 120)));
        agent.send("keep going");
        agent.waitIdle();
        const pg::ChatState st = agent.chatState();
        P.eq("compact.note", has(lastText(st, pg::ChatEntry::Kind::note), "summarized") ? 1 : 0, 1);
        P.eq("compact.usage", has(st.usage, "163K tokens in") && has(st.usage, "summarized") ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Fine.").end()));
        agent.send("next");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        P.eq("compact.history_pruned", m.size(), 2);
        const juce::Array<juce::var> answer = arr(m.isEmpty() ? juce::var() : m[0].getProperty("content", {}));
        P.eq("compact.starts_at_block", !answer.isEmpty() && str(m[0], "role") == "assistant"
                                            && str(answer[0], "type") == "compaction"
                                            && str(answer[0], "content") == "The user built a level control; the dial is at 1.5."
                                            ? 1 : 0, 1);
        bool filesAgain = false;
        for (const auto& b : arr(m.size() > 1 ? m[1].getProperty("content", {}) : juce::var()))
            filesAgain = filesAgain || (has(str(b, "text"), "<file name=\"program.fm\">") && has(str(b, "text"), "// a comment"));
        P.eq("compact.files_sent_again", filesAgain ? 1 : 0, 1);
        P.eq("compact.alternates", alternates(m) ? 1 : 0, 1);
    }

    // ---- COMPACT in the middle of a turn: after a round of tools, the summary's answer asks for another -----------------
    // The message before that answer is the first round's tool results, whose calls the summary takes away.
    {
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .text("Looking at the dials first.")
                                           .tool("toolu_look", "get_status", input({}))
                                           .end("tool_use")));
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .compaction("The user wants the brass preset; the level dial is at 1.5.")
                                           .text("The dial was moved, so let me put it back:")
                                           .tool("toolu_back", "set_dial", input({ { "name", "level" }, { "value", 1.5 } }))
                                           .endCompacted(160000, 2500, 3000, 120, "tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Back where it was.").end()));
        const int before = script->postCount();
        const std::size_t shown = agent.chatState().entries.size();
        agent.send("put the brass preset back");
        agent.waitIdle();
        const pg::ChatState st = agent.chatState();
        P.eq("midturn.requests", script->postCount() - before, 3);
        P.eq("midturn.answered", lastText(st, pg::ChatEntry::Kind::assistant) == "Back where it was." ? 1 : 0, 1);
        int errors = 0;                            // this turn's
        for (std::size_t i = shown; i < st.entries.size(); ++i)
            errors += st.entries[i].kind == pg::ChatEntry::Kind::error ? 1 : 0;
        P.eq("midturn.no_error", errors, 0);
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> first = arr(m.isEmpty() ? juce::var() : m[0].getProperty("content", {}));
        P.eq("midturn.starts_at_block", m.size() == 2 && str(m[0], "role") == "assistant" && !first.isEmpty()
                                            && str(first[0], "type") == "compaction" ? 1 : 0, 1);
        P.eq("midturn.results_answer_calls", alternates(m) ? 1 : 0, 1);
        P.eq("midturn.files_with_results", m.size() == 2 && says(m[1], "<file name=\"program.fm\">") ? 1 : 0, 1);
    }

    // ---- a session saved with the old cut: a tool result whose call the summary took ---------------------------------
    {
        const std::string kept = agent.saveState();
        juce::Array<juce::var> lost, answer, results, messages;
        lost.add(input({ { "type", "tool_result" }, { "tool_use_id", "toolu_gone" }, { "content", "done" } }));
        answer.add(input({ { "type", "compaction" }, { "content", "The user asked for a brass sound." } }));
        answer.add(input({ { "type", "text" }, { "text", "Setting the dial:" } }));
        answer.add(input({ { "type", "tool_use" }, { "id", "toolu_kept" }, { "name", "set_dial" },
                           { "input", input({ { "name", "level" }, { "value", 1.0 } }) } }));
        results.add(input({ { "type", "tool_result" }, { "tool_use_id", "toolu_kept" }, { "content", "level is 1" } }));
        messages.add(input({ { "role", "user" }, { "content", lost } }));
        messages.add(input({ { "role", "assistant" }, { "content", answer } }));
        messages.add(input({ { "role", "user" }, { "content", results } }));
        agent.loadState(claude::toJson(input({ { "version", 1 }, { "messages", messages }, { "entries", juce::Array<juce::var>() } })));
        const juce::Array<juce::var> loaded = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        P.eq("repair.loaded", loaded.size() == 2 && alternates(loaded) ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Carrying on.").end()));
        agent.send("go on");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        P.eq("repair.request", m.size() == 2 && alternates(m) && says(m[1], "go on") ? 1 : 0, 1);
        P.eq("repair.answered", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Carrying on." ? 1 : 0, 1);
        bool gone = true;
        for (const auto& message : m)
            for (const auto& b : arr(message.getProperty("content", {})))
                gone = gone && str(b, "tool_use_id") != "toolu_gone";
        P.eq("repair.orphan_gone", gone ? 1 : 0, 1);
        agent.loadState(kept);                     // the conversation the sections below go on with
    }

    // ---- WORDS: a model that takes no compaction after a summary -------------------------------------------------------
    {
        const std::string kept = agent.saveState(), modelBefore = agent.chatState().model;
        agent.setModel("claude-opus-5-5");
        script->add(fake::Response::ok(fake::Sse().start().compaction("The user built a tremolo.").thinking("The depth next.", "sig-words")
                                           .text("On it.").endCompacted(160000, 2500, 3000, 120)));
        agent.send("sum it up");
        agent.waitIdle();
        P.eq("words.summarized", has(agent.saveState(), "\"compaction\"") && has(agent.saveState(), "sig-words") ? 1 : 0, 1);
        agent.setModel("claude-haiku-5-5");
        script->add(fake::Response::ok(fake::Sse().start("claude-haiku-5-5").thinking("Small thoughts.", "sig-small").text("Fine.").end()));
        agent.send("and on the small one");
        agent.waitIdle();
        const std::string body = script->body(script->postCount() - 1);
        const juce::Array<juce::var> m = messagesOf(body);
        P.eq("words.no_block", !has(body, "\"compaction\"") && !has(body, "context_management")
                                   && !has(script->lastHeader("POST /v1/messages", "anthropic-beta"), "compact") ? 1 : 0, 1);
        P.eq("words.said", m.size() == 3 && str(m[0], "role") == "user" && says(m[1], "The user built a tremolo.") && says(m[1], "On it.")
                               && says(m[2], "and on the small one") ? 1 : 0, 1);
        P.eq("words.no_thinking_of_the_block", has(body, "sig-words") ? 1 : 0, 0);
        P.eq("words.valid", alternates(m) && filled(m) ? 1 : 0, 1);
        agent.setModel("claude-opus-5-5");
        script->add(fake::Response::ok(fake::Sse().start().text("Back.").end()));
        agent.send("and back");
        agent.waitIdle();
        const std::string later = script->body(script->postCount() - 1);
        P.eq("words.append_only", extends(messagesOf(later), m) && alternates(messagesOf(later)) && has(later, "sig-small") ? 1 : 0, 1);
        agent.setModel(modelBefore);
        agent.loadState(kept);                     // the conversation the sections below go on with
    }

    // ---- COMPACT stopped: a Stop after a compaction block started, before its summary came -----------------------------
    {
        const std::string kept = agent.saveState();
        const int before = arr(claude::parseJson(kept).getProperty("messages", {})).size();
        fake::Response stall;
        stall.stream = fake::Sse().start().str()
                     + "event: content_block_start\r\ndata: {\"type\":\"content_block_start\",\"index\":0,"
                       "\"content_block\":{\"type\":\"compaction\"}}\r\n\r\n";
        stall.stall = true;
        script->add(stall);
        agent.send("a third question");
        const auto t0 = std::chrono::steady_clock::now();
        while (script->streaming.load() == 0 && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(10))
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        agent.stop();
        agent.waitIdle();
        const juce::Array<juce::var> after = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        P.ge("compactstop.history_kept", static_cast<double>(after.size()), before + 2.0);
        P.eq("compactstop.no_block", summaryless(after) ? 1 : 0, 0);
        P.eq("compactstop.alternates", alternates(after) ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Carrying on.").end()));
        agent.send("go on");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        P.ge("compactstop.request_kept", static_cast<double>(m.size()), before + 3.0);
        P.eq("compactstop.request_valid", !summaryless(m) && filled(m) && alternates(m) ? 1 : 0, 1);

        // A chat kept in that state by an earlier build: cut at the block, so it starts with the assistant's message.
        juce::Array<juce::var> cutAnswer, messages;
        cutAnswer.add(input({ { "type", "compaction" } }));
        cutAnswer.add(input({ { "type", "text" }, { "text", "(stopped by the user)" } }));
        messages.add(input({ { "role", "assistant" }, { "content", cutAnswer } }));
        agent.loadState(claude::toJson(input({ { "version", 1 }, { "messages", messages }, { "entries", juce::Array<juce::var>() } })));
        const juce::Array<juce::var> loaded = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        P.eq("compactstop.mended_loaded", !loaded.isEmpty() && !summaryless(loaded) && alternates(loaded) && filled(loaded) ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Carrying on.").end()));
        agent.send("go on");
        agent.waitIdle();
        const juce::Array<juce::var> m2 = messagesOf(script->body(script->postCount() - 1));
        P.eq("compactstop.mended_request", !summaryless(m2) && filled(m2) && alternates(m2) && says(m2[m2.size() - 1], "go on")
                                               ? 1 : 0, 1);
        agent.loadState(kept);                     // the conversation the sections below go on with
    }

    // ---- LOOP: a scripted API that summarizes on every request ----------------------------------------------------------
    // Each reply is a summary, a line and a call that keeps the turn going; the first request's input is the whole
    // conversation, each later one what a request starting at a summary carried.
    {
        const std::string kept = agent.saveState();
        const auto summarizing = [&](const std::string& model, int carried) {
            script->add(fake::Response::ok(fake::Sse()
                                               .start(model)
                                               .compaction("The user wants a big panel; the files are as they were.")
                                               .text("Reading the status again.")
                                               .tool("toolu_loop" + std::to_string(script->postCount()) + "_" + std::to_string(carried),
                                                     "get_status", input({}))
                                               .endCompacted(carried, 2500, 3000, 120, "tool_use")));
        };
        const auto triggerOf = [&](int i) {
            const juce::Array<juce::var> edits =
                arr(claude::parseJson(script->body(i)).getProperty("context_management", {}).getProperty("edits", {}));
            return edits.size() == 1 ? static_cast<int>(edits[0].getProperty("trigger", {}).getProperty("value", 0)) : 0;
        };
        const auto turnNotes = [&](std::size_t from) {
            std::string notes;
            const pg::ChatState st = agent.chatState();
            for (std::size_t i = from; i < st.entries.size(); ++i)
                if (st.entries[i].kind == pg::ChatEntry::Kind::note)
                    notes += st.entries[i].text + "\n";
            return notes;
        };

        // A model that reads a million: the second request carries 400,000 after its summary, 80 % of the trigger
        // (500,000), so the trigger goes to 800,000 (what it carried twice over, under the window less a reply);
        // the third carries 450,000, under 60 % of that, and is the turn's third summary: the turn ends.
        agent.setModel("claude-opus-5-5");
        summarizing("claude-opus-5-5", 600000);
        summarizing("claude-opus-5-5", 400000);
        summarizing("claude-opus-5-5", 450000);
        int before = script->postCount();
        std::size_t shown = agent.chatState().entries.size();
        agent.send("redesign the panel");
        agent.waitIdle();
        P.eq("loop.raised_requests", static_cast<int64_t>(script->postCount() - before), 3);
        P.eq("loop.first_trigger", static_cast<int64_t>(triggerOf(before)), 500000);
        P.eq("loop.same_trigger", static_cast<int64_t>(triggerOf(before + 1)), 500000);
        P.eq("loop.raised", static_cast<int64_t>(triggerOf(before + 2)), 800000);
        P.eq("loop.raised_note", has(turnNotes(shown), "summarized 3 times in this turn") ? 1 : 0, 1);
        P.eq("loop.raised_kept", static_cast<int64_t>(static_cast<int>(claude::parseJson(agent.saveState()).getProperty("compact", 0))),
             800000);
        // The chat kept and opened again keeps the raised trigger; a new chat starts with the model's own.
        const std::string raisedChat = agent.saveState();
        agent.loadState(kept);
        agent.loadState(raisedChat);
        script->add(fake::Response::ok(fake::Sse().start().text("Carrying on.").end()));
        agent.send("go on");
        agent.waitIdle();
        P.eq("loop.raised_loaded", static_cast<int64_t>(triggerOf(script->postCount() - 1)), 800000);
        const juce::Array<juce::var> goOn = messagesOf(script->body(script->postCount() - 1));
        P.eq("loop.raised_next_valid", alternates(goOn) && filled(goOn) && !summaryless(goOn) ? 1 : 0, 1);

        // A model that reads 200,000: its trigger is the API's default, and no window can raise it (its room, less a
        // reply of 128,000, is under it). Two requests in a row that summarize end the turn with the note.
        agent.loadState(kept);
        agent.setModel("claude-sonnet-5-5");
        const std::string listed = script->models;
        script->models = fake::modelsBody({ { "claude-opus-5-5", "Claude Opus 5.5", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-sonnet-5-5", "Claude Sonnet 5.5", true, { "low", "medium", "high", "xhigh" }, 128000, true, 200000 } });
        agent.setTransport(std::make_unique<fake::Transport>(script));   // the models are asked for again
        summarizing("claude-sonnet-5-5", 160000);
        summarizing("claude-sonnet-5-5", 140000);
        before = script->postCount();
        shown = agent.chatState().entries.size();
        agent.send("redesign the panel");
        agent.waitIdle();
        P.eq("loop.crowded_requests", static_cast<int64_t>(script->postCount() - before), 2);
        P.eq("loop.crowded_trigger", static_cast<int64_t>(triggerOf(before + 1)), 150000);
        const std::string notes = turnNotes(shown);
        P.eq("loop.crowded_note", has(notes, "no longer fits") && has(notes, "140K tokens") && has(notes, "summarizes at 150K")
                                          && has(notes, "it reads 200K") && has(notes, "program's files (about")
                                          && has(notes, "the plugin and its tools (about") && has(notes, "Claude Opus 5.5 reads 1M tokens") && !has(notes, "1000K")
                                          && has(notes, "new chat") ? 1 : 0, 1);
        P.eq("loop.crowded_not_kept", claude::parseJson(agent.saveState()).hasProperty("compact") ? 1 : 0, 0);
        const juce::Array<juce::var> history = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        const juce::Array<juce::var> first = arr(history.isEmpty() ? juce::var() : history[0].getProperty("content", {}));
        P.eq("loop.crowded_history", !history.isEmpty() && str(history[0], "role") == "assistant" && !first.isEmpty()
                                         && str(first[0], "type") == "compaction" && alternates(history) && filled(history) ? 1 : 0, 1);
        // Nothing lost: the next message goes after the summary, its call answered.
        script->add(fake::Response::ok(fake::Sse().start("claude-sonnet-5-5").text("Carrying on.").end()));
        agent.send("continue");
        agent.waitIdle();
        const juce::Array<juce::var> next = messagesOf(script->body(script->postCount() - 1));
        P.eq("loop.crowded_next_valid", alternates(next) && filled(next) && says(next[next.size() - 1], "continue") ? 1 : 0, 1);

        script->models = listed;
        agent.setTransport(std::make_unique<fake::Transport>(script));
        agent.setModel("claude-opus-5-5");
        agent.loadState(kept);                     // the conversation the sections below go on with
    }

    // ---- PAUSE: a summary pauses, and the plugin sends the files (and the user's message) before Claude goes on --------
    {
        const std::string kept = agent.saveState();
        const pg::Draft draft = processor.editorPort().draft();
        const auto count = [](const std::string& text, const std::string& part) {
            int n = 0;
            for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + part.size()))
                ++n;
            return n;
        };
        const auto textsOf = [](const juce::var& message) {
            std::string all;
            for (const auto& b : arr(message.getProperty("content", {})))
                all += str(b, "text") + "\n";
            return all;
        };
        // Every file of the draft whole in `texts`, each once.
        const auto everyFileOnce = [&](const std::string& texts) {
            bool ok = !draft.files.empty();
            for (const pg::SourceFile& f : draft.files)
                ok = ok && count(texts, "<file name=\"" + f.name + "\"") == 1
                        && has(texts, f.name.size() > 4 && f.name.substr(f.name.size() - 4) == ".cir" ? pg::cir::stripLayout(f.text) : f.text);
            return ok && !has(texts, "unchanged=\"true\"");
        };
        const juce::File dir(juce::String(probe::outPath("chat-pause")));
        dir.deleteRecursively();
        dir.createDirectory();
        const juce::File png = dir.getChildFile("sketch.png");
        {
            juce::Image img(juce::Image::RGB, 40, 30, true);
            juce::Graphics(img).fillAll(juce::Colours::orange);
            juce::FileOutputStream out(png);
            juce::PNGImageFormat().writeImageToStream(img, out);
        }

        // The request summarized ended in the user's own message: it goes again after the block, its picture too,
        // then the state with every file whole.
        agent.attach({ png.getFullPathName().toStdString() });
        agent.waitIdle();
        script->add(fake::Response::ok(fake::Sse().start().compaction("The user is redesigning the panel.").endPaused(600000, 2500)));
        script->add(fake::Response::ok(fake::Sse().start().text("Here is the bigger knob.").end()));
        int before = script->postCount();
        agent.send("make the knobs bigger");
        agent.waitIdle();
        P.eq("pause.own_requests", static_cast<int64_t>(script->postCount() - before), 2);
        const juce::Array<juce::var> edits =
            arr(claude::parseJson(script->body(before)).getProperty("context_management", {}).getProperty("edits", {}));
        P.eq("pause.asked", edits.size() == 1 && static_cast<bool>(edits[0].getProperty("pause_after_compaction", false)) ? 1 : 0, 1);
        juce::Array<juce::var> m = messagesOf(script->body(before + 1));
        const juce::Array<juce::var> block = arr(m.isEmpty() ? juce::var() : m[0].getProperty("content", {}));
        P.eq("pause.block_first", m.size() == 2 && str(m[0], "role") == "assistant" && block.size() == 1
                                      && str(block[0], "type") == "compaction"
                                      && str(block[0], "content") == "The user is redesigning the panel." ? 1 : 0, 1);
        const juce::Array<juce::var> next = arr(m.size() == 2 ? m[1].getProperty("content", {}) : juce::var());
        int images = 0, words = -1, state = -1;
        for (int i = 0; i < next.size(); ++i)
        {
            images += str(next[i], "type") == "image" ? 1 : 0;
            words = str(next[i], "text") == "make the knobs bigger" ? i : words;
            state = str(next[i], "text").rfind("<plugin_state>", 0) == 0 ? i : state;
        }
        P.eq("pause.line", !next.isEmpty() && has(str(next[0], "text"), "summarized just now, before your answer")
                               && has(str(next[0], "text"), "do not read them again") ? 1 : 0, 1);
        P.eq("pause.own_picture", images, 1);
        P.eq("pause.own_words", words > 0 && state > words ? 1 : 0, 1);
        P.eq("pause.files_whole_once", everyFileOnce(textsOf(m[1])) && count(claude::toJson(claude::parseJson(script->body(before + 1)).getProperty("messages", {})), "<plugin_state>") == 1 ? 1 : 0, 1);
        P.eq("pause.answered", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Here is the bigger knob." ? 1 : 0, 1);
        P.eq("pause.note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "summarized") ? 1 : 0, 1);

        // With a planner: its plan, which joined the message the summary took, goes again with it.
        agent.setPlanner("claude-fable-5-2");
        script->add(fake::Response::ok(fake::Sse().start("claude-fable-5-2").text("1. A bigger dial.").end()));
        script->add(fake::Response::ok(fake::Sse().start().compaction("The knobs grew.").endPaused(600000, 2500)));
        script->add(fake::Response::ok(fake::Sse().start().text("Built as planned.").end()));
        before = script->postCount();
        agent.send("bigger still");
        agent.waitIdle();
        agent.setPlanner("");
        const juce::Array<juce::var> planned = messagesOf(script->body(before + 2));
        P.eq("pause.own_plan", script->postCount() - before == 3 && planned.size() == 2 && says(planned[1], "bigger still")
                                   && says(planned[1], "<plan from=\"Claude Fable 5.2\">\n1. A bigger dial.\n</plan>") ? 1 : 0, 1);

        // Kept and opened again: the history starts at the block, and the next request is valid, the files once.
        agent.loadState(agent.saveState());
        script->add(fake::Response::ok(fake::Sse().start().text("Next.").end()));
        agent.send("and the sliders");
        agent.waitIdle();
        m = messagesOf(script->body(script->postCount() - 1));
        P.eq("pause.kept_valid", m.size() == 4 && str(arr(m[0].getProperty("content", {}))[0], "type") == "compaction"
                                     && alternates(m) && filled(m) && !summaryless(m) ? 1 : 0, 1);
        P.eq("pause.kept_files_once", everyFileOnce(textsOf(m[3])) ? 1 : 0, 1);

        // In the middle of the work: a line in place of the tool results, the state after it, and the next tool
        // results without the state again.
        agent.loadState(kept);
        script->add(fake::Response::ok(fake::Sse().start().text("Looking.").tool("toolu_p1", "get_status", input({})).end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().compaction("The status was read; the panel is next.").endPaused(600000, 2500)));
        script->add(fake::Response::ok(fake::Sse().start().tool("toolu_p2", "get_status", input({})).end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Done with the panel.").end()));
        before = script->postCount();
        agent.send("check the status, then the panel");
        agent.waitIdle();
        P.eq("pause.work_requests", static_cast<int64_t>(script->postCount() - before), 4);
        m = messagesOf(script->body(before + 2));
        bool results = false;
        for (const auto& b : arr(m.size() == 2 ? m[1].getProperty("content", {}) : juce::var()))
            results = results || str(b, "type") == "tool_result";
        P.eq("pause.work_line", m.size() == 2 && has(textsOf(m[1]), "in the middle of your work") && !results
                                    && !has(textsOf(m[1]), "check the status, then the panel") ? 1 : 0, 1);
        P.eq("pause.work_files_whole_once", m.size() == 2 && everyFileOnce(textsOf(m[1])) ? 1 : 0, 1);
        m = messagesOf(script->body(before + 3));
        const juce::Array<juce::var> last = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
        P.eq("pause.no_second_state", m.size() == 4 && last.size() == 1 && str(last[0], "type") == "tool_result"
                                          && count(claude::toJson(claude::parseJson(script->body(before + 3)).getProperty("messages", {})), "<plugin_state>") == 1 && alternates(m) ? 1 : 0, 1);

        // A pause with no summary (content null), and one that safeguards refused: the messages stay as they were,
        // and the request goes again as it was, the compaction edit and its beta still there (this history starts at
        // a summary's block, which needs the beta).
        for (const char* stop : { "compaction", "refusal" })
        {
            const std::string key = std::string("pause.null_") + stop;
            script->add(fake::Response::ok(fake::Sse().start().compactionNull().endPaused(600000, 0, stop)));
            script->add(fake::Response::ok(fake::Sse().start().text("Carried on whole.").end()));
            before = script->postCount();
            std::size_t shown = agent.chatState().entries.size();
            agent.send(std::string("again, ") + stop);
            agent.waitIdle();
            const juce::var b0 = claude::parseJson(script->body(before)), b1 = claude::parseJson(script->body(before + 1));
            P.eq(key + "_requests", static_cast<int64_t>(script->postCount() - before), 2);
            P.eq(key + "_same_messages", claude::toJson(b0.getProperty("messages", {})) == claude::toJson(b1.getProperty("messages", {}))
                                             ? 1 : 0, 1);
            P.eq(key + "_edit_kept", b0.hasProperty("context_management") && claude::toJson(b1.getProperty("context_management", {}))
                                                                                  == claude::toJson(b0.getProperty("context_management", {}))
                                         && has(script->lastHeader("POST /v1/messages", "anthropic-beta"), "compact-2026-01-12")
                                         ? 1 : 0, 1);
            bool error = false, noted = false;
            const pg::ChatState st = agent.chatState();
            for (std::size_t i = shown; i < st.entries.size(); ++i)
            {
                error = error || st.entries[i].kind == pg::ChatEntry::Kind::error;
                noted = noted || has(st.entries[i].text, "could not be summarized");
            }
            P.eq(key + "_answered", !error && noted && lastText(st, pg::ChatEntry::Kind::assistant) == "Carried on whole." ? 1 : 0, 1);
            P.eq(key + "_history", !summaryless(arr(claude::parseJson(agent.saveState()).getProperty("messages", {}))) ? 1 : 0, 1);
        }
        // Twice in a row: the turn ends after exactly two requests, with the note, the history as the API takes it.
        script->add(fake::Response::ok(fake::Sse().start().compactionNull().endPaused(600000, 0)));
        script->add(fake::Response::ok(fake::Sse().start().compactionNull().endPaused(600000, 0)));
        before = script->postCount();
        agent.send("and once more");
        agent.waitIdle();
        P.eq("pause.null_twice_requests", static_cast<int64_t>(script->postCount() - before), 2);
        P.eq("pause.null_twice_note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "could not be summarized, twice in a row")
                                          && has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "continue") ? 1 : 0, 1);
        const juce::Array<juce::var> twice = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        P.eq("pause.null_twice_history", alternates(twice) && filled(twice) && !summaryless(twice) ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Asked again.").end()));
        agent.send("and the next turn");
        agent.waitIdle();
        const juce::Array<juce::var> nextTurn = messagesOf(script->body(script->postCount() - 1));
        P.eq("pause.null_next_turn", claude::parseJson(script->body(script->postCount() - 1)).hasProperty("context_management")
                                         && alternates(nextTurn) && filled(nextTurn) && !summaryless(nextTurn)
                                         && lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Asked again." ? 1 : 0, 1);

        // A turn ended by the summaries' bound right after a pause (a 200,000-token model): the message after the block
        // waits in the history with the user's words and the files; kept and opened again, the next message joins it
        // and the files go once.
        agent.loadState(kept);
        agent.setModel("claude-sonnet-5-5");
        const std::string listed = script->models;
        script->models = fake::modelsBody({ { "claude-opus-5-5", "Claude Opus 5.5", true, { "low", "medium", "high", "xhigh", "max" } },
                                            { "claude-sonnet-5-5", "Claude Sonnet 5.5", true, { "low", "medium", "high", "xhigh" }, 128000, true, 200000 } });
        agent.setTransport(std::make_unique<fake::Transport>(script));
        script->add(fake::Response::ok(fake::Sse().start("claude-sonnet-5-5").compaction("A first summary.").endPaused(160000, 2500)));
        script->add(fake::Response::ok(fake::Sse().start("claude-sonnet-5-5").compaction("A second summary.").endPaused(140000, 2500)));
        before = script->postCount();
        agent.send("redesign it");
        agent.waitIdle();
        P.eq("pause.bound_requests", static_cast<int64_t>(script->postCount() - before), 2);
        P.eq("pause.bound_note", has(lastText(agent.chatState(), pg::ChatEntry::Kind::note), "no longer fits") ? 1 : 0, 1);
        agent.loadState(agent.saveState());
        script->add(fake::Response::ok(fake::Sse().start("claude-sonnet-5-5").text("Going on.").end()));
        agent.send("continue");
        agent.waitIdle();
        m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> first = arr(m.isEmpty() ? juce::var() : m[0].getProperty("content", {}));
        P.eq("pause.bound_kept", m.size() == 2 && !first.isEmpty() && str(first[0], "content") == "A second summary."
                                     && alternates(m) && filled(m) ? 1 : 0, 1);
        P.eq("pause.bound_joined", m.size() == 2 && has(textsOf(m[1]), "redesign it") && has(textsOf(m[1]), "continue")
                                       && everyFileOnce(textsOf(m[1])) ? 1 : 0, 1);
        script->models = listed;
        agent.setTransport(std::make_unique<fake::Transport>(script));
        agent.setModel("claude-opus-5-5");

        // Web search on: a request may summarize more than once (the trigger is checked at each sampling step); the
        // last summary starts the history.
        agent.loadState(kept);
        agent.setWeb(true);
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .compaction("A first summary, while searching.")
                                           .text("Searching on.")
                                           .compaction("A second summary, after the search.")
                                           .text("Found it.")
                                           .endCompacted(600000, 2500, 3000, 120)));
        script->add(fake::Response::ok(fake::Sse().start().text("Next.").end()));
        agent.send("search for a reference");
        agent.waitIdle();
        agent.send("go on");
        agent.waitIdle();
        agent.setWeb(false);
        m = messagesOf(script->body(script->postCount() - 1));
        const juce::Array<juce::var> start = arr(m.isEmpty() ? juce::var() : m[0].getProperty("content", {}));
        P.eq("pause.web_last_summary", m.size() == 2 && !start.isEmpty() && str(start[0], "type") == "compaction"
                                           && str(start[0], "content") == "A second summary, after the search."
                                           && !has(script->body(script->postCount() - 1), "A first summary") && alternates(m)
                                           ? 1 : 0, 1);
        agent.loadState(kept);                     // the conversation the sections below go on with
    }

    // ---- EMPTY: a reply with nothing to keep ---------------------------------------------------------------------------
    {
        const std::string kept = agent.saveState();
        const auto lastMessage = [&] {
            const juce::Array<juce::var> h = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
            return h.isEmpty() ? juce::var() : h[h.size() - 1];
        };
        const auto placeholder = [](const juce::var& message) {
            const juce::Array<juce::var> c = arr(message.getProperty("content", {}));
            return str(message, "role") == "assistant" && !c.isEmpty() && str(c[c.size() - 1], "type") == "text"
                && str(c[c.size() - 1], "text") == "(no answer)";
        };
        // No block at all.
        script->add(fake::Response::ok(fake::Sse().start().end()));
        agent.send("anything");
        agent.waitIdle();
        P.eq("empty.placeholder", placeholder(lastMessage()) && arr(lastMessage().getProperty("content", {})).size() == 1 ? 1 : 0, 1);
        P.eq("empty.shown", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "(no answer)" ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Hello.").end()));
        agent.send("again");
        agent.waitIdle();
        const juce::Array<juce::var> m = messagesOf(script->body(script->postCount() - 1));
        P.eq("empty.request_valid", filled(m) && alternates(m) ? 1 : 0, 1);

        // Text that is only white space.
        script->add(fake::Response::ok(fake::Sse().start().text(" \n\n ").end()));
        agent.send("anything else");
        agent.waitIdle();
        P.eq("empty.blank_placeholder", placeholder(lastMessage()) && arr(lastMessage().getProperty("content", {})).size() == 1 ? 1 : 0, 1);
        P.eq("empty.blank_shown", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "(no answer)" ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Hello again.").end()));
        agent.send("and again");
        agent.waitIdle();
        const juce::Array<juce::var> m2 = messagesOf(script->body(script->postCount() - 1));
        P.eq("empty.blank_request_valid", filled(m2) && alternates(m2) ? 1 : 0, 1);

        // Thinking alone: the thinking kept as it came, the line after it.
        script->add(fake::Response::ok(fake::Sse().start().thinking("Nothing to say.", "sig-alone").end()));
        agent.send("think about it");
        agent.waitIdle();
        const juce::Array<juce::var> c = arr(lastMessage().getProperty("content", {}));
        P.eq("empty.thinking_kept", c.size() == 2 && str(c[0], "type") == "thinking" && str(c[0], "signature") == "sig-alone"
                                        && str(c[0], "thinking") == "Nothing to say." && placeholder(lastMessage()) ? 1 : 0, 1);

        // Thinking alone, cut off at max_tokens: it goes back as it came, no line and no "(no answer)", and the turn
        // goes on from it.
        {
            const std::size_t shown = agent.chatState().entries.size();
            const int from = script->postCount();
            script->add(fake::Response::ok(fake::Sse().start().thinking("A long thought.", "sig-cut-alone").end("max_tokens")));
            script->add(fake::Response::ok(fake::Sse().start().text("Finished.").end()));
            agent.send("think long");
            agent.waitIdle();
            const pg::ChatState st = agent.chatState();
            juce::var cut;
            for (const auto& message : arr(claude::parseJson(agent.saveState()).getProperty("messages", {})))
                if (has(claude::toJson(message), "sig-cut-alone"))
                    cut = message;
            const juce::Array<juce::var> cc = arr(cut.getProperty("content", {}));
            P.eq("empty.cutoff_thinking_kept", cc.size() == 1 && str(cc[0], "type") == "thinking"
                                                   && str(cc[0], "signature") == "sig-cut-alone" ? 1 : 0, 1);
            int noAnswer = 0;
            for (std::size_t i = shown; i < st.entries.size(); ++i)
                noAnswer += st.entries[i].kind == pg::ChatEntry::Kind::assistant && st.entries[i].text == "(no answer)" ? 1 : 0;
            P.eq("empty.cutoff_no_entry", noAnswer, 0);
            P.eq("empty.cutoff_went_on", script->postCount() - from == 2
                                             && has(lastText(st, pg::ChatEntry::Kind::note), "goes on from where it stopped")
                                             && lastText(st, pg::ChatEntry::Kind::assistant) == "Finished." ? 1 : 0, 1);
        }

        // Blank text beside a tool call: the blank text goes, the thinking and the call stay exactly as they came.
        {
            script->add(fake::Response::ok(fake::Sse()
                                               .start()
                                               .thinking("Look first.", "sig-beside")
                                               .text("\n\n")
                                               .tool("toolu_beside", "get_status", input({}))
                                               .end("tool_use")));
            script->add(fake::Response::ok(fake::Sse().start().text("Looked.").end()));
            agent.send("look");
            agent.waitIdle();
            const juce::Array<juce::var> h = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
            int at = -1;
            for (int i = 0; i < h.size(); ++i)
                if (has(claude::toJson(h[i]), "toolu_beside") && str(h[i], "role") == "assistant")
                    at = i;
            const juce::Array<juce::var> bc = arr(at >= 0 ? h[at].getProperty("content", {}) : juce::var());
            P.eq("empty.beside_call_kept", bc.size() == 2 && str(bc[0], "type") == "thinking" && str(bc[0], "signature") == "sig-beside"
                                               && str(bc[0], "thinking") == "Look first." && str(bc[1], "type") == "tool_use"
                                               && str(bc[1], "id") == "toolu_beside" && str(bc[1], "name") == "get_status"
                                               && claude::toJson(bc[1].getProperty("input", {})) == "{}" ? 1 : 0, 1);
            bool answered = false;
            for (const auto& b : arr(at >= 0 && at + 1 < h.size() ? h[at + 1].getProperty("content", {}) : juce::var()))
                answered = answered || (str(b, "type") == "tool_result" && str(b, "tool_use_id") == "toolu_beside");
            P.eq("empty.beside_call_answered", answered && filled(h) && alternates(h) ? 1 : 0, 1);
        }

        // A reply the API paused with nothing in it: nothing kept (a placeholder would be a prefill), and the
        // continuation follows the user's message.
        const int pauseFrom = script->postCount();
        script->add(fake::Response::ok(fake::Sse().start().end("pause_turn")));
        script->add(fake::Response::ok(fake::Sse().start().text("Done after the pause.").end()));
        agent.send("search for it");
        agent.waitIdle();
        const juce::Array<juce::var> resent = messagesOf(script->body(pauseFrom + 1));
        P.eq("empty.pause_resent", script->postCount() - pauseFrom == 2 && !resent.isEmpty()
                                       && str(resent[resent.size() - 1], "role") == "user" && filled(resent) ? 1 : 0, 1);
        const juce::Array<juce::var> h = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        P.eq("empty.pause_history", filled(h) && alternates(h) && says(h[h.size() - 1], "Done after the pause.") ? 1 : 0, 1);

        // A chat kept with an empty reply and a blank one by an earlier build: mended when it loads.
        juce::Array<juce::var> q1, q2, blank, messages;
        q1.add(input({ { "type", "text" }, { "text", "first" } }));
        q2.add(input({ { "type", "text" }, { "text", "second" } }));
        blank.add(input({ { "type", "text" }, { "text", "  " } }));
        messages.add(input({ { "role", "user" }, { "content", q1 } }));
        messages.add(input({ { "role", "assistant" }, { "content", juce::Array<juce::var>() } }));
        messages.add(input({ { "role", "user" }, { "content", q2 } }));
        messages.add(input({ { "role", "assistant" }, { "content", blank } }));
        agent.loadState(claude::toJson(input({ { "version", 1 }, { "messages", messages }, { "entries", juce::Array<juce::var>() } })));
        const juce::Array<juce::var> loaded = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        P.eq("empty.mended_loaded", loaded.size() == 4 && placeholder(loaded[1]) && placeholder(loaded[3]) && says(loaded[2], "second")
                                        && filled(loaded) ? 1 : 0, 1);
        script->add(fake::Response::ok(fake::Sse().start().text("Third.").end()));
        agent.send("third");
        agent.waitIdle();
        const juce::Array<juce::var> m3 = messagesOf(script->body(script->postCount() - 1));
        P.eq("empty.mended_request", m3.size() == 5 && filled(m3) && alternates(m3) ? 1 : 0, 1);

        // A chat kept with blank text beside a tool call: the blank text goes, the call and its result stay.
        {
            juce::Array<juce::var> q, call, result, done, kept2;
            q.add(input({ { "type", "text" }, { "text", "look" } }));
            const juce::var use = input({ { "type", "tool_use" }, { "id", "toolu_kept_call" }, { "name", "get_status" },
                                          { "input", input({}) } });
            const juce::var res = input({ { "type", "tool_result" }, { "tool_use_id", "toolu_kept_call" }, { "content", "status" } });
            call.add(input({ { "type", "text" }, { "text", " \n" } }));
            call.add(use);
            result.add(res);
            done.add(input({ { "type", "text" }, { "text", "Looked." } }));
            kept2.add(input({ { "role", "user" }, { "content", q } }));
            kept2.add(input({ { "role", "assistant" }, { "content", call } }));
            kept2.add(input({ { "role", "user" }, { "content", result } }));
            kept2.add(input({ { "role", "assistant" }, { "content", done } }));
            agent.loadState(claude::toJson(input({ { "version", 1 }, { "messages", kept2 }, { "entries", juce::Array<juce::var>() } })));
            const juce::Array<juce::var> l = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
            const juce::Array<juce::var> lc = arr(l.size() == 4 ? l[1].getProperty("content", {}) : juce::var());
            const juce::Array<juce::var> lr = arr(l.size() == 4 ? l[2].getProperty("content", {}) : juce::var());
            P.eq("empty.beside_call_mended", lc.size() == 1 && claude::toJson(lc[0]) == claude::toJson(use) && lr.size() == 1
                                                 && claude::toJson(lr[0]) == claude::toJson(res) && filled(l) && alternates(l) ? 1 : 0, 1);
        }
        agent.loadState(kept);                     // the conversation the sections below go on with
    }

    // ---- PROMPT --------------------------------------------------------------------------------------------------------
    {
        const std::string kept = agent.saveState();
        const std::string print = str(claude::parseJson(kept), "prompt");
        P.eq("prompt.saved", print.size() == 16 ? 1 : 0, 1);
        // The factory projects come from the website once asked for (the binary holds none).
        P.eq("prompt.factory_from_the_website", has(pg::ChatAgent::systemPrompt(), "come from the website once the user asks for them")
                                                    && !has(pg::ChatAgent::systemPrompt(), "come with the plugin") ? 1 : 0, 1);
        juce::Array<juce::var> question, reply, thought, again, messages;
        question.add(input({ { "type", "text" }, { "text", "a pad" } }));
        reply.add(input({ { "type", "thinking" }, { "thinking", "Slow saws" }, { "signature", "sig-old" } }));
        reply.add(input({ { "type", "text" }, { "text", "Here it is." } }));
        thought.add(input({ { "type", "thinking" }, { "thinking", "Cut off" }, { "signature", "sig-cut" } }));
        again.add(input({ { "type", "text" }, { "text", "more" } }));
        messages.add(input({ { "role", "user" }, { "content", question } }));
        messages.add(input({ { "role", "assistant" }, { "content", reply } }));
        messages.add(input({ { "role", "user" }, { "content", again } }));
        messages.add(input({ { "role", "assistant" }, { "content", thought } }));
        const auto thinkingBlocks = [&] {
            int n = 0;
            for (const auto& message : arr(claude::parseJson(agent.saveState()).getProperty("messages", {})))
                for (const auto& b : arr(message.getProperty("content", {})))
                    n += str(b, "type") == "thinking" ? 1 : 0;
            return n;
        };
        const auto session = [&](const juce::var& prompt) {
            juce::var o = input({ { "version", 1 }, { "messages", messages }, { "entries", juce::Array<juce::var>() } });
            if (!prompt.isVoid())
                o.getDynamicObject()->setProperty("prompt", prompt);
            return claude::toJson(o);
        };
        agent.loadState(session(juce::var()));
        P.eq("prompt.old_session_no_thinking", thinkingBlocks(), 0);
        const juce::Array<juce::var> loaded = arr(claude::parseJson(agent.saveState()).getProperty("messages", {}));
        P.eq("prompt.old_session_valid", loaded.size() == 4 && alternates(loaded) && says(loaded[1], "Here it is.")
                                             && says(loaded[3], "(no answer)") ? 1 : 0, 1);
        agent.loadState(session(juce::String("0123456789abcdef")));
        P.eq("prompt.other_prompt_no_thinking", thinkingBlocks(), 0);
        agent.loadState(session(juce::String(print)));
        P.eq("prompt.same_prompt_kept", thinkingBlocks(), 2);
        agent.loadState(kept);                     // the conversation the sections below go on with
    }

    // ---- STOP ----------------------------------------------------------------------------------------------------------
    {
        fake::Response stall = fake::Response::ok(fake::Sse().start().text("Halfway"));
        stall.stall = true;
        script->add(stall);
        agent.send("go");
        const auto t0 = std::chrono::steady_clock::now();
        while (script->streaming.load() == 0 && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(10))
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        P.eq("stop.streaming", agent.chatState().busy ? 1 : 0, 1);
        P.eq("stop.partial_shown", lastText(agent.chatState(), pg::ChatEntry::Kind::assistant) == "Halfway" ? 1 : 0, 1);
        const auto s0 = std::chrono::steady_clock::now();
        agent.stop();
        agent.waitIdle();
        P.le("stop.prompt_ms", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - s0).count(), 500.0);
        const pg::ChatState s = agent.chatState();
        P.eq("stop.idle", s.busy ? 1 : 0, 0);
        P.eq("stop.note", lastText(s, pg::ChatEntry::Kind::note) == "Stopped." ? 1 : 0, 1);
        const juce::var saved = claude::parseJson(agent.saveState());
        const juce::Array<juce::var> m = arr(saved.getProperty("messages", {}));
        const juce::Array<juce::var> c = arr(m.isEmpty() ? juce::var() : m[m.size() - 1].getProperty("content", {}));
        P.eq("stop.history_text", c.size() == 1 && str(c[0], "text") == "Halfway" ? 1 : 0, 1);
        P.eq("stop.alternates", alternates(m) ? 1 : 0, 1);
    }

    // ---- BUSY: a call of Claude Desktop's that takes the chat while send() joins the last turn ----------------------
    {
        P.eq("busy.file", agent.mcpCall("write_file", input({ { "name", "busy.fm" }, { "content", "// busy\n" } })).isError
                                  || agent.mcpCall("write_file", input({ { "name", "unsent.fm" }, { "content", "// never sent to the chat\n" } })).isError ? 1 : 0, 0);
        std::atomic<bool> release{ false }, inCall{ false };
        std::thread call;
        agent.setFileWriteHookForTests([&](int) {
            inCall = true;
            while (!release.load())
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        });
        // Between send()'s two looks: the call starts on a thread of its own (as the MCP link's worker) and holds the
        // chat until it is released.
        agent.setSendHookForTests([&] {
            call = std::thread([&] {
                agent.mcpCall("edit_file", input({ { "name", "busy.fm" }, { "old_text", "// busy" }, { "new_text", "// busy, edited" } }));
            });
            while (!inCall.load())
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        });
        const int posts = script->postCount();
        const bool taken = agent.send("while Claude Desktop works");
        agent.setSendHookForTests(nullptr);
        const pg::ChatState during = agent.chatState();
        int typed = 0;
        for (const pg::ChatEntry& e : during.entries)
            typed += e.kind == pg::ChatEntry::Kind::user && e.text == "while Claude Desktop works" ? 1 : 0;
        P.eq("busy.desktop_holds", during.busy ? 1 : 0, 1);
        P.eq("busy.send_refused", !taken && typed == 0 && script->postCount() == posts ? 1 : 0, 1);
        release = true;
        call.join();
        agent.setFileWriteHookForTests(nullptr);
        agent.waitIdle();
        P.eq("busy.idle_after", !agent.chatState().busy && script->postCount() == posts ? 1 : 0, 1);
        // Sent again: the state made for the message that was refused never went, so a file Claude has not seen goes whole.
        script->add(fake::Response::ok(fake::Sse().start().text("There.").end()));
        agent.send("while Claude Desktop works");
        agent.waitIdle();
        const juce::Array<juce::var> again = messagesOf(script->body(posts));
        P.eq("busy.sent_again_with_state", !again.isEmpty() && says(again[again.size() - 1], "<file name=\"unsent.fm\">\n// never sent to the chat\n") ? 1 : 0, 1);
        agent.mcpCall("delete_file", input({ { "name", "busy.fm" } }));
        agent.mcpCall("delete_file", input({ { "name", "unsent.fm" } }));
    }

    // ---- STATE ---------------------------------------------------------------------------------------------------------
    {
        // A tool's row carries its outcome (ChatEntry::failed), never read out of its words: a file named errors.fm
        // written is no failure, a run that did not compile is one; the session keeps it.
        const pg::Draft was = processor.editorPort().draft();
        const std::string first = was.files.empty() ? std::string("program.fm") : was.files[0].name;
        const std::string firstText = was.files.empty() ? levelProgram() : was.files[0].text;
        script->add(fake::Response::ok(fake::Sse()
                                           .start()
                                           .tool("toolu_x1", "write_file", input({ { "name", "errors.fm" }, { "content", "// notes\n" } }))
                                           .tool("toolu_x2", "write_file", input({ { "name", juce::String(first) },
                                                                                   { "content", "this is no program" } }))
                                           .tool("toolu_x3", "run_program", input({}))
                                           .tool("toolu_x4", "write_file", input({ { "name", juce::String(first) },
                                                                                   { "content", juce::String(firstText) } }))
                                           .tool("toolu_x5", "run_program", input({}))
                                           .tool("toolu_x6", "delete_file", input({ { "name", "errors.fm" } }))
                                           .end("tool_use")));
        script->add(fake::Response::ok(fake::Sse().start().text("Back as it was.").end()));
        agent.send("show me a run that fails");
        agent.waitIdle();
        processor.settle();
        const pg::ChatState s = agent.chatState();
        int wroteErrors = -1, failedRuns = 0, runs = 0;
        for (const pg::ChatEntry& e : s.entries)
        {
            if (e.kind != pg::ChatEntry::Kind::tool)
                continue;
            if (has(e.text, "errors.fm") && has(e.text, "wrote"))
                wroteErrors = e.failed ? 1 : 0;
            if (e.text.rfind("ran it", 0) == 0)
            {
                ++runs;
                failedRuns += e.failed ? 1 : 0;
            }
        }
        P.eq("state.tool_named_error_not_failed", wroteErrors, 0);
        P.eq("state.tool_failed_run", runs >= 2 && failedRuns >= 1 && !s.entries.empty() ? failedRuns : -1, 1);
    }
    {
        juce::MemoryBlock state;
        processor.getStateInformation(state);
        pg::Processor second;
        second.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        const pg::ChatState a = agent.chatState(), b = second.chatAgent().chatState();
        bool same = a.entries.size() == b.entries.size();
        for (std::size_t i = 0; same && i < a.entries.size(); ++i)
            same = a.entries[i].kind == b.entries[i].kind && a.entries[i].text == b.entries[i].text;
        P.eq("state.entries", same ? 1 : 0, 1);
        bool outcomes = a.entries.size() == b.entries.size();
        int failed = 0;
        for (std::size_t i = 0; outcomes && i < a.entries.size(); ++i)
        {
            outcomes = a.entries[i].failed == b.entries[i].failed;
            failed += b.entries[i].failed ? 1 : 0;
        }
        P.eq("state.tool_outcomes_kept", outcomes && failed >= 1 ? 1 : 0, 1);
        P.ge("state.entry_count", static_cast<double>(b.entries.size()), 20.0);
        const auto history = [](pg::ChatAgent& x) { return claude::toJson(claude::parseJson(x.saveState()).getProperty("messages", {})); };
        P.eq("state.history", history(agent) == history(second.chatAgent()) ? 1 : 0, 1);
    }

    // ---- OLD -----------------------------------------------------------------------------------------------------------
    {
        // What a build from before 2026-10-28 left: a sign-in's token (sealed as the key's file is: a copy of it stands
        // in), and chat.json's "account" and "use" with the account chosen.
        const juce::File tokenFile = keys.getChildFile("account-token.bin");
        const juce::File chatJson = keys.getChildFile("chat.json");
        P.eq("old.setup", keys.getChildFile("anthropic-key.bin").copyFileTo(tokenFile) ? 1 : 0, 1);
        {
            juce::var json = juce::JSON::parse(chatJson);   // the choice the sections above stored
            if (json.getDynamicObject() == nullptr)
                json = juce::var(new juce::DynamicObject());
            json.getDynamicObject()->setProperty("account", "alice");
            json.getDynamicObject()->setProperty("use", "account");
            chatJson.replaceWithText(juce::JSON::toString(json));
        }
        const std::string model = pg::chatstore::loadChoice().model;
        pg::Processor older;
        pg::ChatAgent& a = older.chatAgent();
        const std::string json = chatJson.loadFileAsString().toStdString();
        P.eq("old.token_deleted", tokenFile.exists() ? 1 : 0, 0);
        P.eq("old.fields_deleted", has(json, "\"account\"") || has(json, "\"use\"") || has(json, "alice") ? 1 : 0, 0);
        P.eq("old.choice_kept", !model.empty() && pg::chatstore::loadChoice().model == model ? 1 : 0, 1);
        P.eq("old.key_ready", a.chatState().ready() ? 1 : 0, 1);

        // A session saved by such a build: the sign-in's note, a turn through the server.
        a.loadState(R"({"version":1,"prompt":"0","messages":[)"
                    R"({"role":"user","content":[{"type":"text","text":"hello through the server"}]},)"
                    R"({"role":"assistant","content":[{"type":"text","text":"Through the server."}]}],"entries":[)"
                    R"({"k":"note","t":"Signed in as alice: the chat goes through the TestingPlayground server, charged to your account ($5.00 credit left)."},)"
                    R"({"k":"user","t":"hello through the server"},{"k":"assistant","t":"Through the server."}]})");
        P.eq("old.session_loads", static_cast<int64_t>(a.chatState().entries.size()), 3);
        auto oldScript = std::make_shared<fake::Script>();
        oldScript->models = script->models;
        a.setTransport(std::make_unique<fake::Transport>(oldScript));
        oldScript->add(fake::Response::ok(fake::Sse().start().text("With your key.").end()));
        a.send("and now?");
        a.waitIdle();
        const pg::ChatState s = a.chatState();
        P.eq("old.turn_answered", lastText(s, pg::ChatEntry::Kind::assistant) == "With your key." ? 1 : 0, 1);
        P.eq("old.turn_with_key", oldScript->lastHost("POST /v1/messages") == claude::kHost
                                      && oldScript->lastHeader("POST /v1/messages", "x-api-key") == fake::fakeKey()
                                      && !oldScript->lastHas("POST /v1/messages", "authorization") ? 1 : 0, 1);
        P.eq("old.models_with_key", oldScript->lastHost("GET /v1/models?limit=100") == claude::kHost
                                        && oldScript->lastHeader("GET /v1/models?limit=100", "x-api-key") == fake::fakeKey() ? 1 : 0, 1);
        {
            const juce::Array<juce::var> m = messagesOf(oldScript->body(0));
            P.eq("old.history", m.size() == 3 && alternates(m) && says(m[0], "hello through the server") ? 1 : 0, 1);
        }
        bool other = false;
        for (const std::string& path : oldScript->paths)
            other = other || (path != "POST /v1/messages" && path != "GET /v1/models?limit=100");
        for (const std::string& host : oldScript->hosts)
            other = other || host != claude::kHost;
        P.eq("old.nothing_else_asked", other ? 1 : 0, 0);

        // The key removed: the chat asks for the key, and for nothing else, and sends nothing.
        a.forgetKey();
        const std::size_t n = oldScript->paths.size();
        a.send("anyone?");
        a.waitIdle();
        const std::string error = lastText(a.chatState(), pg::ChatEntry::Kind::error);
        P.eq("old.no_key_asks_for_key", has(error, "API key") && !has(error, "ign in") ? 1 : 0, 1);
        P.eq("old.no_key_nothing_sent", static_cast<int64_t>(oldScript->paths.size() - n), 0);
        P.eq("old.saved_again", a.saveKey(fake::fakeKey(), why) ? 1 : 0, 1);
    }

    // ---- SILENT --------------------------------------------------------------------------------------------------------
    {
        constexpr bool kInstrument = pg::product::kIsInstrument;
        pg::Processor q;
        q.setRateAndBufferSizeDetails(48000.0, 256);
        // As a state load compiles one: no program before it to go back to.
        const pg::CompileStatus made = q.compiler().compileNow(pg::singleFile(
            std::string("module ") + (kInstrument ? "Voice" : "Effect") + "\n{\n    int spins;\n"
            + (kInstrument ? "    void start(float note, float velocity) {}\n    bool" : "    void")
            + " process(float* restrict left, float* restrict right, int n)\n    {\n        while (1)\n            spins = spins + 1;\n"
            + (kInstrument ? "        return true;\n" : "") + "    }\n};\n"), false);
        q.prepareToPlay(48000.0, 256);
        juce::AudioBuffer<float> buffer(2, 256);
        buffer.clear();
        juce::MidiBuffer midi;
        if (kInstrument)
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0);
        q.processBlock(buffer, midi);
        for (const auto by = std::chrono::steady_clock::now() + probe::kWorkWait;
             !q.compiler().status().stopped && std::chrono::steady_clock::now() < by;)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        q.poll();
        auto quiet = std::make_shared<fake::Script>();
        quiet->models = script->models;
        q.chatAgent().setTransport(std::make_unique<fake::Transport>(quiet));
        quiet->add(fake::Response::ok(fake::Sse().start().text("It stopped.").end()));
        q.chatAgent().send("why is it silent?");
        q.chatAgent().waitIdle();
        const juce::Array<juce::var> m = messagesOf(quiet->body(0));
        P.eq("silent.state_says_so", made.ok && !m.isEmpty() && says(m[0], "What plays: nothing (the program that played stopped)\nLast compile: "
                                                                          "stopped as it played, and nothing plays now:\n") ? 1 : 0, 1);
    }

    // ---- MODELS: a models list that did not come is asked for again, once a turn ------------------------------------
    {
        const pg::chatstore::Choice chosen = pg::chatstore::loadChoice();
        pg::chatstore::saveChoice({ "claude-mythos-5-2", "high", false, false, "" });   // a model the built-in list lacks
        pg::Processor fresh;
        pg::ChatAgent& a = fresh.chatAgent();
        auto s2 = std::make_shared<fake::Script>();
        s2->models = fake::modelsBody({ { "claude-mythos-5-2", "Claude Mythos 5.2", true, { "low", "medium", "high" }, 100000, true } });
        a.setTransport(std::make_unique<fake::Transport>(s2));
        const std::string gets = "GET /v1/models?limit=100";
        const auto turnOf = [&](const std::string& words) {
            s2->add(fake::Response::ok(fake::Sse().start().text("Yes.").end()));
            a.send(words);
            a.waitIdle();
        };
        const auto lastBody = [&] { return claude::parseJson(s2->body(s2->postCount() - 1)); };
        const auto ownValues = [&](const juce::var& b) {
            return static_cast<int>(b.getProperty("max_tokens", 0)) == 100000
                && str(b.getProperty("output_config", {}), "effort") == "high"
                && b.getProperty("context_management", {}).isObject();
        };
        // A Stop while the list is asked for: no list.
        s2->holdGets = true;
        a.send("one");
        const auto t0 = std::chrono::steady_clock::now();
        while (s2->heldGets.load() == 0 && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(10))
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        a.stop();
        s2->holdGets = false;
        a.waitIdle();
        P.eq("models.stopped_once", s2->count(gets), 1);
        // Overloaded (529): the built-in list's values for this turn.
        s2->modelsStatus = 529;
        turnOf("two");
        P.eq("models.overloaded_asked_again", s2->count(gets), 2);
        P.eq("models.overloaded_builtin", s2->postCount() == 1 && !ownValues(lastBody())
                                              && static_cast<int>(lastBody().getProperty("max_tokens", 0)) == 64000 ? 1 : 0, 1);
        // No connection.
        s2->modelsStatus = 0;
        turnOf("three");
        P.eq("models.unreachable_asked_again", s2->count(gets), 3);
        // The list comes: the model's own max_tokens, level and compaction.
        s2->modelsStatus = 200;
        turnOf("four");
        P.eq("models.listed_at_last", s2->count(gets), 4);
        P.eq("models.own_values", ownValues(lastBody()) ? 1 : 0, 1);
        bool listed = false;
        for (const pg::ChatModel& m : a.chatState().models)
            listed = listed || m.id == "claude-mythos-5-2";
        P.eq("models.menu", listed ? 1 : 0, 1);
        // Listed: not asked again.
        turnOf("five");
        P.eq("models.not_again", s2->count(gets), 4);
        // A turn of several requests asks once.
        s2->modelsStatus = 529;
        a.setTransport(std::make_unique<fake::Transport>(s2));   // the list forgotten: asked at the next turn
        s2->add(fake::Response::ok(fake::Sse().start().tool("toolu_m", "get_status", input({})).end("tool_use")));
        turnOf("six");
        P.eq("models.once_a_turn", s2->count(gets) == 5 && s2->postCount() == 6 ? 1 : 0, 1);
        // A 200 whose body was cut short: no list, asked for again at the next turn.
        const std::string whole = s2->models;
        s2->modelsStatus = 200;
        s2->models = whole.substr(0, whole.size() / 2);
        turnOf("seven");
        s2->models = whole;
        turnOf("eight");
        P.eq("models.cut_short_asked_again", s2->count(gets) == 7 && ownValues(lastBody()) ? 1 : 0, 1);
        pg::chatstore::saveChoice(chosen);
    }

    // ---- CHOICES: chat.json held by another program as the agent begins ------------------------------------------------
    if (const std::string no = probe::noUnreadable(); no.empty())
    {
        const pg::chatstore::Choice chosen = pg::chatstore::loadChoice();
        const pg::chatstore::ProviderChoice provider = pg::chatstore::loadProvider();
        const juce::File chatJson = keys.getChildFile("chat.json");
        const std::filesystem::path path = pg::files::pathOf(chatJson.getFullPathName().toStdString());
        const pg::chatstore::Choice kept{ "claude-sonnet-5-5", "high", false, true, "claude-fable-5-2" };
        const auto isKept = [&](const pg::chatstore::Choice& c, const std::string& effort) {
            return c.model == kept.model && c.effort == effort && !c.fast && c.web && c.planner == kept.planner;
        };
        const auto shown = [](const pg::ChatState& s) { return pg::chatstore::Choice{ s.model, s.effort, s.fast, s.web, s.planner }; };
        const auto begun = [&] {                             // a plugin opened while the file is held
            const probe::Unreadable held(path);
            return std::make_unique<pg::Processor>();
        };
        const auto notes = [](const pg::ChatState& s, const char* words) {
            return static_cast<int>(std::count_if(s.entries.begin(), s.entries.end(), [&](const pg::ChatEntry& e) {
                return e.kind == pg::ChatEntry::Kind::note && has(e.text, words);
            }));
        };
        pg::chatstore::saveProvider({});
        pg::chatstore::saveChoice(kept);
        {
            const auto late = begun();
            pg::ChatAgent& a = late->chatAgent();
            const std::string before = a.chatState().model;
            a.setEffort("low");
            const pg::ChatState s = a.chatState();
            P.eq("choices.pick_keeps_the_rest", before != kept.model && isKept(pg::chatstore::loadChoice(), "low") && isKept(shown(s), "low")
                                                    && notes(s, "are in use now") == 1 ? 1 : 0, 1);
        }
        pg::chatstore::saveChoice(kept);
        {
            const auto late = begun();
            pg::ChatAgent& a = late->chatAgent();
            const juce::String was = chatJson.loadFileAsString();
            {
                const probe::Unreadable held(path);
                a.setEffort("low");
                a.setEffort("max");
            }
            const pg::ChatState s = a.chatState();
            P.eq("choices.held_pick_said", s.effort == "max" && notes(s, "could not be kept") == 1 && was.isNotEmpty()
                                               && chatJson.loadFileAsString() == was ? 1 : 0, 1);
            juce::MemoryBlock session;
            late->getStateInformation(session);
            P.eq("choices.held_pick_kept_later", isKept(pg::chatstore::loadChoice(), "max") && isKept(shown(a.chatState()), "max") ? 1 : 0, 1);
        }
        pg::chatstore::saveChoice(kept);
        {
            const auto late = begun();
            pg::ChatAgent& a = late->chatAgent();
            bool still = false;
            {
                const probe::Unreadable held(path);
                late->poll();
                still = a.chatState().model != kept.model && a.chatState().entries.empty();
            }
            late->poll();
            late->poll();
            const pg::ChatState s = a.chatState();
            P.eq("choices.poll_takes_them", still && isKept(shown(s), "high") && notes(s, "are in use now") == 1 ? 1 : 0, 1);
        }
        {
            pg::ChatProvider ollama{ "openai", "http://localhost:11434/v1", "" };
            pg::chatstore::saveProvider({ ollama.kind, ollama.base, { { pg::chatstore::modelKey(ollama.kind, ollama.base), "qwen-probe:32b" } }, {} });
            const auto late = begun();
            pg::ChatAgent& a = late->chatAgent();
            auto there = std::make_shared<fake::Script>();
            a.setTransport(std::make_unique<fake::Transport>(there));
            a.send("hello");
            a.waitIdle();
            const pg::ChatState s = a.chatState();
            const bool anthropic = std::find(there->hosts.begin(), there->hosts.end(), std::string(claude::kHost)) != there->hosts.end();
            P.eq("choices.message_to_the_provider", there->postCount() > 0 && !anthropic && s.provider.base == ollama.base
                                                        && s.model == "qwen-probe:32b" ? 1 : 0, 1);
        }
        const auto unknown = [](const pg::ChatState& s) {
            return static_cast<int>(std::count_if(s.entries.begin(), s.entries.end(), [](const pg::ChatEntry& e) {
                return e.kind == pg::ChatEntry::Kind::error && has(e.text, "cannot be read now") && has(e.text, "nothing was sent");
            }));
        };
        const std::string post = "POST /v1/messages";
        const auto afterThePress = [] { std::this_thread::sleep_for(pg::ChatAgent::kSamePress + std::chrono::milliseconds(50)); };
        const std::string waiting = R"({"version":1,"prompt":"0","asking":"toolu_q","messages":[)"
                                    R"({"role":"user","content":[{"type":"text","text":"a pad"}]},)"
                                    R"({"role":"assistant","content":[{"type":"tool_use","id":"toolu_q","name":"ask_user","input":{}}]}],"entries":[)"
                                    R"({"k":"user","t":"a pad"},{"k":"question","t":"Which?","o":true,"q":[{"h":"","q":"Which?","m":false,)"
                                    R"("o":[{"l":"Warm","d":""},{"l":"Bright","d":""}]}]}]})";
        {
            // Held, a server on this machine chosen in it and Anthropic's key kept: the words go nowhere until the user
            // sends them again.
            auto held = std::make_unique<probe::Unreadable>(path);
            pg::Processor late;
            pg::ChatAgent& a = late.chatAgent();
            auto there = std::make_shared<fake::Script>();
            there->add(fake::Response::ok(fake::Sse().start().text("Hello.").end()));
            a.setTransport(std::make_unique<fake::Transport>(there));
            const bool first = a.send("hello");
            a.waitIdle();
            const pg::ChatState s = a.chatState();
            std::printf("choices: %s\n", lastText(s, pg::ChatEntry::Kind::error).c_str());
            P.eq("choices.held_nothing_sent", !first && there->paths.empty() && unknown(s) == 1 && s.entries.size() == 1 ? 1 : 0, 1);
            afterThePress();
            const bool again = a.send("hello");
            a.waitIdle();
            P.eq("choices.held_sent_again", again && there->postCount() == 1 && there->lastHost(post) == claude::kHost
                                                && unknown(a.chatState()) == 1 ? 1 : 0, 1);
            // The file opens: the chat goes to the provider kept in it, and says where the messages go.
            late.poll();
            const bool still = a.chatState().provider.kind == "anthropic";
            held.reset();
            late.poll();
            const pg::ChatState open = a.chatState();
            std::printf("choices: %s\n", lastText(open, pg::ChatEntry::Kind::note).c_str());
            P.eq("choices.opened_says_where", still && open.provider.kind == "openai" && open.model == "qwen-probe:32b"
                                                  && notes(open, "are in use now. The chat talks to Ollama") == 1
                                                  && notes(open, "go to localhost:11434.") == 1 ? 1 : 0, 1);
        }
        {
            // One press that comes twice (a second click on an option), words sent right after it, and a held Return's
            // repeats: nothing goes. A try whose calls a busy machine spread over more than one press's time is made again.
            const probe::Unreadable held(path);
            bool judged = false, stays = false;
            for (int k = 0; k < 8 && !judged; ++k)
            {
                pg::Processor late;
                pg::ChatAgent& a = late.chatAgent();
                auto there = std::make_shared<fake::Script>();
                a.setTransport(std::make_unique<fake::Transport>(there));
                a.loadState(waiting);
                const auto began = std::chrono::steady_clock::now();
                a.answer({ "Warm" });
                a.answer({ "Warm" });
                bool sent = a.send("hello");
                auto last = std::chrono::steady_clock::now();
                judged = last - began < pg::ChatAgent::kSamePress;
                // A held Return: its repeats go on past one press's time, each soon after the one before.
                for (const auto from = last; judged && last - from < pg::ChatAgent::kSamePress + std::chrono::milliseconds(300);)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    sent = a.send("hello") || sent;
                    const auto now = std::chrono::steady_clock::now();
                    judged = now - last < pg::ChatAgent::kSamePress;
                    last = now;
                }
                a.waitIdle();
                const pg::ChatState s = a.chatState();
                stays = !sent && s.asking && there->paths.empty() && unknown(s) == 1;
            }
            if (judged)
                P.eq("choices.held_same_press", stays ? 1 : 0, 1);
            else
                probe::skip(P, "choices.held_same_press", "this machine took longer than one press over three calls, eight times");
        }
        {
            const probe::Unreadable held(path);
            pg::Processor late;
            pg::ChatAgent& a = late.chatAgent();
            auto there = std::make_shared<fake::Script>();
            there->add(fake::Response::ok(fake::Sse().start().text("Warm it is.").end()));
            a.setTransport(std::make_unique<fake::Transport>(there));
            a.loadState(waiting);
            const bool asked = a.chatState().asking;
            a.answer({ "Warm" });
            a.waitIdle();
            const pg::ChatState s = a.chatState();
            const bool open = s.asking && there->paths.empty() && unknown(s) == 1;
            afterThePress();
            a.answer({ "Warm" });
            a.waitIdle();
            P.eq("choices.held_question_open", asked && open && !a.chatState().asking && there->postCount() == 1 ? 1 : 0, 1);
        }
        {
            const auto late = begun();
            pg::ChatAgent& a = late->chatAgent();
            a.setTransport(std::make_unique<fake::Transport>(std::make_shared<fake::Script>()));
            bool picked = false;
            {
                const probe::Unreadable held(path);
                picked = a.setProvider({ "gemini", "", "" }, fake::fakeGeminiKey(), why) && a.setProvider({ "anthropic", "", "" }, "", why);
            }
            late->poll();
            P.eq("choices.held_anthropic_stands", picked && a.chatState().provider.kind == "anthropic"
                                                      && pg::chatstore::loadProvider().kind == "anthropic" ? 1 : 0, 1);
        }
        pg::chatstore::saveProvider({});
        pg::chatstore::saveChoice(kept);
        {
            const auto late = begun();
            pg::ChatAgent& a = late->chatAgent();
            const std::string level = a.chatState().effort;      // what an agent begins with
            {
                const probe::Unreadable held(path);
                a.setEffort("max");
                a.setEffort(level);
                a.setWeb(true);
                a.setWeb(false);
            }
            late->poll();
            const auto stands = [&](const pg::chatstore::Choice& c) {
                return c.model == kept.model && c.effort == level && !c.web && c.planner == kept.planner;
            };
            P.eq("choices.held_defaults_stand", level != kept.effort && stands(shown(a.chatState()))
                                                    && stands(pg::chatstore::loadChoice()) ? 1 : 0, 1);
        }
        pg::chatstore::saveProvider(provider);
        pg::chatstore::saveChoice(chosen);
    }
    else
        for (const char* row : { "choices.pick_keeps_the_rest", "choices.held_pick_said", "choices.held_pick_kept_later",
                                 "choices.poll_takes_them", "choices.message_to_the_provider", "choices.held_nothing_sent",
                                 "choices.held_sent_again", "choices.opened_says_where", "choices.held_same_press",
                                 "choices.held_question_open", "choices.held_anthropic_stands", "choices.held_defaults_stand" })
            probe::skip(P, row, no);

    // ---- NEW -----------------------------------------------------------------------------------------------------------
    {
        agent.newChat();
        P.eq("new.entries", static_cast<int64_t>(agent.chatState().entries.size()), 0);
        P.eq("new.history", arr(claude::parseJson(agent.saveState()).getProperty("messages", {})).size(), 0);
    }

    pg::chatstore::setDirectoryForTests(juce::File());
    keys.deleteRecursively();
    return P.finish();
}
