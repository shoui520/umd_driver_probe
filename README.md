# UMD Driver Probe

Tiny PSP/Adrenaline GAME plugin for checking which UMD ISO driver a running
game actually booted with.


```text
SELECT + L + R
```

The plugin writes:

```text
ms0:/seplugins/umd_driver_probe.txt
```

Example log:

```text
A before sctrlHENFindDriver
B driver_umd ...
C driver_name_ptr ...
D driver_name ...
E driver_name2_ptr ...
F driver_name2 ...
G driver_funcs ...
Z done
```

Expected values:

```text
driver_name2 UMD9660
```

means non-NP9660 (M33/Inferno).

```text
driver_name2 NP9660
```

means Sony NP9660/Galaxy, even if a launcher UI said Inferno.
