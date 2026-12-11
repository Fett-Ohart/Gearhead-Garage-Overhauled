# Upscale trial (part 2.1)

Four crops (workshop tools, sign-in logo, auction panel, title bar) upscaled 4x
with realesrgan-ncnn-vulkan, compared with blocky and plain smooth 4x.
Sheet: `docs/upscale-trial.png` (made by `tools/upscale_sheet.py`, crops in /tmp/up).

Command per model:
`realesrgan-ncnn-vulkan -i crops -o out/<model> -n <model> -s 4`
(models: realesrgan-x4plus, realesrgan-x4plus-anime, realesr-animevideov3).

Speed: cloud lavapipe (CPU Vulkan) takes ~5 min per full 640x480 screen; a real GPU is far faster.
