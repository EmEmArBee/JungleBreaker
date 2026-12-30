# Installing Jungle Breaker (and going back to stock)

The FM-1 has a single flash bank and no debug header. Charge it, use a data-capable USB-C cable plugged straight into
the computer, and do not unplug it while it is being written.

Keep a copy of M-VAVE's stock firmware (`FM-1.fwsc`) before the first install.

## Install

Download `jungle-breaker-X.Y.fwsc` from the repository's Releases page and install it with fm1-base's web installer
(Chrome or Edge), <https://charlesvestal.github.io/fm1-base/install/>, or from a clone of this repository:

```
python3 base/tools/fm1_install.py jungle-breaker-X.Y.fwsc
```

If the FM-1 runs M-VAVE's FM1 Open firmware, put the stock firmware back first: its updater only accepts M-VAVE's
own packages.

## Back to stock

```
python3 base/tools/fm1_install.py FM-1.fwsc
```

## If something goes wrong

| Symptom | What to do |
| --- | --- |
| The running firmware can't be reached | Hold OCT- and OCT+ for 5 seconds (update mode), then install again |
| A crash screen | Press a key to restart; `python3 base/tools/fm1_remote.py log` reads the crash record |
| The install stopped half-way | Run the same install again |
| Nothing at all | See the [FM-1-RE recovery notes](https://github.com/AL-255/FM-1-RE) |
