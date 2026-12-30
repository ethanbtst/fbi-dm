<div align="center">
    <h1 style="margin: 0">
        fbi-dm
    </h1>
</div>

<div align="center">
    Framebuffer image/info display manager
</div>
</br>

![Custom](./assets/custom.gif)

## Why do this?
I saw this [reddit post](https://www.reddit.com/r/Gentoo/comments/1g63itl/does_anyone_know_how_to_recreate_this/) that showed a neat little image and prompt
during the boot process. Being a Touhou fan and someone who likes to make things look
cool, I went ahead and tried to make something.

Previously I was using a bash script and [imgfb](https://github.com/sophuric/imgfb) 
to achieve this which worked but only somewhat. It is now being written in C with 
minimal dependencies so I can learn play around with it.

I also get to play with software rendering, framebuffer drawing and packaging which
is neat.

## Installation
To install simply clone, make and make install:
```
git clone https://git.ethanbtst.ca/fbi-dm && cd fbi-dm
make
sudo make install
```

After, disable any display manager on tty and enable `fbi-dm@tty1.service`

### For Arch users
A PKGBUILD is available. Make sure `base-devel` is installed.
```
mkdir fbi-dm && cd fbi-dm
wget https://git.ethanbtst.ca/fbi-dm/plain/PKGBUILD
makepkg -si
```

## Customization
To customize edit `/etc/fbi-dm/config.ini`

By default the images shown are the penguins found when booting the
system (if enabled when building the kernel). The big image will be
your distro's logo if its there.

The spinning image is disabled by default. If enabled, it would
make one rotation every 4 seconds at 50 fps (framebuffer drawing
is slow).

Config options:
```
# Images
small_pic        = path to image (default: /etc/fbi-dm/img/linux_logo.png)
big_pic          = "distro" or path to image (default: distro)
small_max_h      = maximum small image height in pixels (default: 80)
small_max_w      = maximum small image width in pixels (default: 80)
big_max_h        = maximum big image height in pixels (default: 200)
big_max_w        = maximum big image width in pixels (default: 200)
spin             = true/false, spin the big image (default: false)
rotation_period  = seconds per full rotation (default: 4)

# Information
top_text         = string shown above the info block (default: "Welcome!")
hostname         = true/false, show hostname (default: true)
kernel           = true/false, show kernel version (default: true)
date             = strftime format for the date (default: "%A %B %d, %Y")
time             = strftime format for the time (default: "%R:%S")
battery          = true/false, show battery status (default: false)
brightness       = true/false, show brightness (default: false)

# Other
timeout          = seconds of inactivity before blanking monitors, 0 to disable (default: 180)
backend          = "fbdev" or "drm" (default: fbdev)
fps              = target frames per second, 1-1000 (default: 50)
```

### Backends

fbi-dm supports two display backends:

- **fbdev** (default): Uses the legacy framebuffer device (`/dev/fb0`)
- **drm**: Uses the modern DRM/KMS (Direct Rendering Manager / Kernel Mode Setting) API (`/dev/dri/card0`). Better for systems without framebuffer support or when you want more control over display modes.

To use DRM/KMS, set `backend = drm` in your config file.