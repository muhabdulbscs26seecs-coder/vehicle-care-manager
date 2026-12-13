# Git and GitHub workflow

## One-time setup (everyone)

1. Install Git from https://git-scm.com and create a free GitHub account.
2. Tell Git who you are. Use the same email as your GitHub account so your commits
   count as yours (Sir can see contributions per member):

       git config --global user.name "Your Name"
       git config --global user.email "you@example.com"

3. Clone the repository once (the owner sends the link):

       git clone https://github.com/OWNER/vehicle-care-manager.git
       cd vehicle-care-manager

   If a browser window asks you to sign in to GitHub, sign in. GitHub Desktop or the
   Source Control tab in VS Code do the same job with buttons.

## Daily routine

    git switch main
    git pull                                   # get everyone's latest work
    git switch -c m4-alerts                    # first time on a task: new branch
    # ... write code, compile, test ...
    git add src/maintenance.cpp include/maintenance.h
    git commit -m "M4: add kmUntilDue and getAlertLevel"
    git push -u origin m4-alerts               # first push of this branch
    # later pushes of the same branch: just   git push

Then open GitHub, click "Compare & pull request", write one line on what changed, and ask
a teammate to review. After the review, click "Merge pull request". Everyone then runs
`git switch main` and `git pull`.

## Rules

- Commit small and often (at least every working session), with a message that starts with
  the module: `M3: ...`, `M6: ...`.
- Edit only your own module's files. `types.h` and the other headers change only after the
  group agrees, in a Pull Request that all three approve.
- Always `git pull` on `main` before you start working, and before you open a Pull Request.
- Never commit build output, `.exe` files or your personal `data/*.txt` (the `.gitignore`
  already blocks them).
- Code must compile before you push: `g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o vcm`.
- Do not copy code from the internet or from AI tools without understanding it and writing
  where it came from in a comment: the project brief requires original work and
  acknowledged sources.

## If something goes wrong

- "Your branch is behind": run `git pull`.
- Merge conflict: Git marks both versions inside `<<<<<<<` and `>>>>>>>`. Keep the right
  lines, delete the markers, then `git add` the file and `git commit`. Ask a teammate if
  unsure; do not delete other people's work.
- Pushed something wrong: tell the group before doing anything drastic.

## Before submission

Make sure the repository is readable by Sir (make it public, or add him as a collaborator
if the course allows), the README has build instructions, and every member has commits.
