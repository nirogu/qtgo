# Accessibility

We want people with disabilities to be able to play Go and Gomoku,
learn how to use QtGo and contribute to the project. If a barrier
gets in your way, [report it or ask for help](#reporting-accessibility-issues).

## Play with the keyboard

From the board, press `Alt+G` for **Game**, `Alt+V` for **View**, `Alt+S` for
**Settings** or `Alt+H` for **Help**.
Navigate with the arrow keys, press `Enter` to choose a command or
`Esc` to dismiss the menu. Use `Ctrl+Q` to quit.

1. Press `Ctrl+N` to open **New game**. Use `Tab` and `Shift+Tab` to move
   between settings and the arrow keys to change a selection. For Go,
   press `Space` on **Advanced rules** to show or hide Ko and Komi.
   **About these rules** expands the same way.
2. Activate **Start** to focus the board. Press `C` for coordinate labels,
   `Home` to center the cursor or `End` to jump to the last move.
3. Move one intersection at a time with the arrow keys. A black-and-white
   square marks the cursor. On your turn, a translucent stone inside the
   square previews your move on an empty intersection.
   You can keep exploring while the computer thinks and after the game ends.
   Press `Space` or `Enter` to play on your turn. If focus moves to a button,
   use `Tab` or `Shift+Tab` to return to the board.
4. In Go, press `P` to pass. In either game, press `Ctrl+R` and confirm
   to resign. After two consecutive passes or a resignation in Go, press
   `S` to toggle **Score marks** when available. Squares mark territory
   and crosses mark dead stones. After a resignation these marks are
   estimates. Press `D` to open **Score details** for the move count,
   settings and scoring information. Use `Page Down` and `Page Up` to
   scroll the panel while the arrow keys move the board cursor.
   Press `D` again to close the panel.
   You can also tab to the button and press `Space`. When available,
   the table lists Black's points first and White's second. Press
   `Ctrl+Z` to undo and resume play with focus on the board.
5. From the board, press `Ctrl+S` to save an `.sgf` file or `Ctrl+O` to
   open one. If you have unsaved moves in an unfinished game, QtGo asks
   before you close the window, resign, restart, start a new game or load
   another game. Tab to **Save** or **Discard** and press `Space` to continue.
   When resigning, the choices are **Save and resign** and **Resign without
   saving**. **Cancel** is the default. Press `Esc` to return to the board.
6. Press `Ctrl+H` to review either game. Focus starts on the latest
   entry in the move list. Press `Up` or `Down` to step through moves
   and `Home` or `End` to jump to the start or end. Each numbered move
   shows the player's color followed by a coordinate, **Pass** or **Resign**.
   Press `Tab` to explore the read-only board with the arrow keys.
   `Home` centers the cursor and `End` jumps to the stone played in the
   selected move. Press `Shift+Tab` to return to the move list. The cursor
   stays on the same intersection across moves.
   Press `Ctrl+C` to copy the full record or `Ctrl+S` to save it as SGF.
   Saving keeps your place in the list. Press `Esc` to return to the board.
7. To continue from an earlier position, select it in the list, tab to
   **Resume from here** and press `Space`. **No** is the default and
   keeps History open. Choose **Yes** to discard later moves and any
   result. Focus returns to the board.

To change the board appearance, press `Alt+V` and use the arrow keys
to select **Board theme** or **Stone style**. Press `Right` to open the
submenu, then `Up` or `Down` to select an option. Press `Enter` to apply
it and return to the board.

To select GNU Go, press `Alt+S` and choose **GNU Go executable...**.
Press `Alt+B` for **Browse...** or `Alt+A` for automatic detection.
Tab to **OK** and press `Space` to save.

To reset preferences, press `Alt+S` and choose **Restore defaults...**.
**Cancel** is the default. Tab to **Restore defaults** and press `Space`
to confirm, or press `Esc` to cancel. Focus returns to the board.

Press `F1` from the board to open the **User Manual**. Use `Tab` to reach
the topic list or press `Ctrl+F` to find text. Press `Enter` for the next
match. Focus stays in the search field. QtGo requests an announcement of
the matching sentence or a shorter excerpt for long passages. It also
reports when the search returns to the beginning or finds no matches.
Press `Esc` to close the manual.

See the [shortcut list](MANUAL.md#keyboard-shortcuts),
[what to expect with a screen reader](#what-to-expect-with-a-screen-reader) and
[screen reader limitations](#known-limitations).

## Explore the board with a screen reader

Focus the main board and use the arrow keys to explore one intersection
at a time. The board's accessible name gives the game and size. Its
description gives the coordinates and contents of the current intersection,
plus whose turn it is when you can play. For example, after Black plays
in the center of a 19 by 19 board, the description reads "K10, black
stone, last move. White to play".

Coordinates are available even when labels are hidden. Columns skip I,
and rows count up from the bottom. The description also identifies
points on a winning line in Gomoku. In Go, turn on **Score marks** with
`S` when available to include territory and dead stones.

QtGo requests a short announcement when you
move the keyboard cursor. For example, pressing Right from K10 on an
empty board gives "L10, empty". Moving the mouse updates the description
without requesting speech.

## Follow moves with a screen reader

The status below the board includes an accessible description of the
latest move or attempted placement. QtGo also
requests announcements for both players, including the computer. You
can leave the cursor in place and follow play elsewhere on the board.

- A placement gives the color and coordinate, any captures and the next
  turn or result. For example, "Black played C1, capturing 2 stones.
  White to play".
- A rejected move identifies the intersection and explains whether it
  was occupied, illegal in Go or would make a forbidden overline in Gomoku.
- QtGo reports passes, resignations, how many moves Undo removed, when
  the computer is thinking and the game result.

Press `End` on the board to jump to the last move and hear its coordinates
and stone color. Press `End` again to repeat the description. If no one
has played yet or the last move was a pass or a resignation, QtGo
announces that instead and leaves the cursor in place.

Loading a game or resuming from History gives the current status without
announcing each earlier move.

After a Go game, press `D` or activate **Score details** to hear the move
count, settings and available scoring information. QtGo reads Black's
value first in each category. It identifies estimates after resignation
and explains when totals are hidden. Press `D` to close the panel and
again to repeat the announcement.

## Priorities

- Let players set up a game, play moves and use dialogs with the
  keyboard alone. Keep it clear which control has focus.
- Make it easy to find the board cursor, identify the last move and
  tell whose turn it is.
- Keep board exploration and move results accessible to screen reader
  users. See [known limitations](#known-limitations).
- Explain how to play and contribute in plain language so readers can
  follow the instructions without seeing screenshots.

## Contributor expectations

For interface changes, try the affected task using only the keyboard.
Check that you can see where focus moves, reach each action and return
to play after closing a dialog. Provide a cue besides color for new
game information. Update the [usage instructions](MANUAL.md)
when controls or shortcuts change.

Follow the [contributing guide](CONTRIBUTING.md#build-and-test). Add or
update tests for changed behavior and rebuild and run `ctest --preset dev` for code
changes. Continuous integration runs the full suite, including offscreen
tests for keyboard movement, placing stones and accessible descriptions.
The widget tests also check announcement events when
the platform plugin supports accessibility.

In your pull request, describe the task you tried, your environment,
what worked and any barriers or gaps in testing. Include any assistive
technology you tested with.

## Reporting accessibility issues

[Open a GitHub issue](https://github.com/nirogu/qtgo/issues/new/choose) to
report a barrier or ask for help. Tell us what you were trying to do,
what you expected and what happened. Share any of these details
that you have.

- Steps to reproduce the problem, or a link to the affected documentation.
- Your operating system and QtGo version or commit.
- The game, board size and input method, or your browser for a web page.
- Any assistive technology you used and what it announced or displayed.

Screenshots and recordings are optional. You do not need to disclose
a disability.

### Severity

Tell us whether the barrier stopped you, required a workaround or made
the task harder. For example, could you place a stone but lose track
of where your opponent played? You do not need to assign a severity
level. The maintainer uses the impact on the task to prioritize reports.

### How we respond

The maintainer uses the issue thread to acknowledge reports, ask
questions, share available workarounds and post updates. Response and
fix times vary. If a fix is proposed, you can try it and comment on
whether it resolves the problem for you.

## Ownership and maintenance

The repository maintainer reviews accessibility reports and proposed
fixes. The maintainer also reviews this statement when controls, platforms
or testing practices change. When maintainership changes, the incoming
maintainer takes over this statement and any open reports.

## Supported environments

QtGo is a desktop application built with Qt 6.8 or newer. The project
packages it for Arch Linux on x86-64 and runs automated tests on
Ubuntu. Players can use a mouse or the
[keyboard shortcuts](MANUAL.md#keyboard-shortcuts).

### What to expect with a screen reader

- **Setting up a game.** Your screen reader can read the selected game,
  board size and rules. In Go, expand **Advanced rules** to hear the Ko
  and Komi settings.
- **Playing.** Use the arrow keys to hear the coordinates and contents of
  each intersection. Announcements cover moves, captures, rejected
  placements, whose turn it is and the result. You can hear the computer's
  reply without moving the cursor.
- **Reviewing a game.** Press `Ctrl+H` and use `Up` and `Down` to hear
  each move. Press `Tab` to hear the current intersection on the read-only
  board. Press `End` to locate the selected move or use the arrow keys
  to explore nearby stones. Press `Shift+Tab` to return to the move list.
  Saving from History keeps your place. After a Go game,
  press `D` to hear the settings and available score breakdown.
- **Confirming an action.** Your screen reader can read the question and
  the default button. If you have unsaved moves, press `Tab` to hear your
  options or `Esc` to cancel.
- **Searching the manual.** Press `F1`, then `Ctrl+F`. Type a search term
  and press `Enter` to hear each match in context. You can also hear when
  the search returns to the beginning or finds no matches.

We tested QtGo with the Orca 51.2 screen reader, and we verified the
text Orca generated for speech.

## Known limitations

Automatic speech depends on the platform and screen reader.

## Feedback and improvements

[Start a discussion in an issue](https://github.com/nirogu/qtgo/issues/new/choose)
or [submit a pull request](CONTRIBUTING.md#submit-a-pull-request) to
suggest changes to this statement or our testing practices. For a
barrier you encounter, follow the
[reporting steps](#reporting-accessibility-issues).
