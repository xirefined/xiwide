- `/xw` (and Windower's `//xw`) starts with the version running and when it loaded, so you can tell after an update
  whether the new one is the one running.
- For contributors: with `XIWIDE_WINDOWER` in `local.env`, `install.ps1` installs both loaders from one run, one build
  and one version (`-AshitaOnly` for Ashita's alone); neither is copied unless both DLLs are there.
