# Which branch is for what

The guide is the same on all three branches. What stands beside it is not. This checkout
is `start`.

All three are in a private repository. **The public copy** is `start` alone, and there its
branch is called `main`.

| Branch | What is beside the guide | What you do with it |
| --- | --- | --- |
| `start` | The build setup, and what the chapters supply: scripts, scenes, pictures and tests. Of the engine there is only the log, an old camera, and a `Main.cpp` with next to nothing in it. | Begin here. Make a branch of your own from it, and type into that. |
| `main` | The owner's own engine, as far as the guide has been typed there. | Nothing. No page needs it. |
| `reference-main` | The finished program: the code of every chapter, all tests, and in `REFERENCE.md` what was measured. | Keep it in a second folder. Look things up there, and work there on the chapters that say so. |

The guide has 66 chapters and two lessons without a number: Renderer convergence after
Chapter 39, and the one on settings after Chapter 57. Long ones run over several pages, and
the index lists each page. Chapter 44 is planned and not written. No other chapter needs it.

With the public copy you can do Chapters 1 to 39, 45 and 59 to 67, and Renderer convergence.
Chapter 54 works there, too: open the fold near its top, "If you would rather type into your
own program". The other chapters, the lesson on settings and the prepared exercises need the
finished program, and that is not public. The large files of the public copy are ordinary
files, so you need no Git LFS for it.

## Your own folder

What you type goes into your branch of `start`. If a chapter names a file that is not there,
you are about to write it. (A test that a chapter supplies lies in `Tests/TutorialHarness/`
already. The chapter says which lines `premake5.lua` needs for it, and `GenerateProjects.bat
--tutorial-tests` then makes its project.)

Compare with the finished program as often as you like. But do not copy a whole file from it:
later chapters have been in it. (With the public copy, compare with the worked solutions on
the pages.)

**A newer version of the public copy** comes with `git pull --rebase origin main`. Commit your
own work first: Git puts it on top of the new version. Without `--rebase` that command stops
with `refusing to merge unrelated histories`, because each version is one new commit without a
past. If Git reports a conflict that you do not want to solve, `git rebase --abort` takes
everything back.

<a id="prepared-reference-exercises"></a>

## A second folder, with the finished program

**Not with the public copy:** the finished program is not in it, and the first command below
stops with `fatal: invalid reference: reference-main`. What you can do without it stands
[at the top of this page](#which-branch-is-for-what).

You need it for three things:

- Chapters 40 to 43 and 46 to 52 are **problems in the finished program**, all but pages 2
  to 4 of Chapter 40.
- Those three pages, Chapters 53 to 58 and the lesson on settings are **typed into it**, as it
  was on the day before. Each page has the command that takes you back to that day.
- A **prepared exercise** is a copy of it with one piece missing.

In the folder with your own branch, type this. The new folder lies beside it, and both share
one history:

```powershell
git worktree add ..\PillowFort-finished reference-main
cd ..\PillowFort-finished
git submodule update --init --recursive
.\GenerateProjects.bat
```

Then type the commands of such a page at the root of *that* folder. A prepared exercise makes
its copy in `Build/LearningStages/`, and a small program without a window in
`Build/SourceCheckpoints/`. Edit and build the copy. The finished program itself does not
notice what you change there.

Where a page names a file of the finished program, it says where the file lies, seen from the
root of that folder, without a link: `Tests/TutorialHarness/Stages/README.md`, for example.
