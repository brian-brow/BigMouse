# BigMouse

BigMouse is a Hyprland plugin to allow your cursor to grow when shaken.

Built against Hyprland 0.56.2

## Installation

Use the package manager hyprpm to install BigMouse.
```bash
hyprpm update
hyprpm add https://github.com/brian-brow/BigMouse
hyprpm enable big-mouse
hyprpm reload
```

To load on every login add this to hyprland.lua

```lua
hl.on("hyprland.start", function()
  hl.exec_cmd("hyprpm reload")
end)
```

## Contributing
Feel free, although this is mainly for my personal use

## License
[MIT](https://choosealicense.com/licenses/mit/)
