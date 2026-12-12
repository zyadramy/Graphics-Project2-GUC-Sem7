<#
  Builds the video cards (VD0) as 1920x1080 SVG + PNG in docs/video/cards/:
  01 university, 02 course, 03 project, 04 students, 06 thank you (with the model credits).
  Section 05 is the game recording itself, so it has no card.

  The backgrounds are bg-living-room.jpg (cards 1-4) and bg-bedroom.jpg (thank you), next to the cards.
  They start as renders of the theme mock-ups; swap in screenshots of our game later with
  -LivingRoomImage / -BedroomImage and run the script again. The PNGs are exported with
  Microsoft Edge (headless), which ships with Windows.

  Usage (from the repo root; the defaults are our team name and the 4 students):
    powershell -ExecutionPolicy Bypass -File tools\make_video_cards.ps1
    powershell -ExecutionPolicy Bypass -File tools\make_video_cards.ps1 -TeamName "Our team" -Students "Name 1","Name 2","Name 3","Name 4"
  Other options:
    -GameName "Nobody Home"                     the title on card 3 and the thank-you card
    -Credits "line 1","line 2"                  the credit lines on the thank-you card
    -LivingRoomImage shot.png -BedroomImage b.png   new backgrounds (any size; cropped to 16:9)
    -Logo path\to\guc-logo.png                  the GUC logo for card 1 (copied as guc-logo.png)
    -PngOnly                                    only re-export the PNGs from the SVGs
#>
param(
  [string]$GameName = 'Nobody Home',
  [string]$TeamName = "Gr$([char]0xE1)ficos R$([char]0xE1)pidos", # Graficos Rapidos with accented a's: [char] keeps this file ASCII for PowerShell 5.1
  [string[]]$Students = @('Ziad Ramy Mohamed', 'Abdulrahman Elzeny', 'Abdulrahman Osama', 'Mohannad Tamer'),
  [string[]]$Credits = @(
    'The player: "Middle aged man looking at a phone" by Karthik PK',
    '"Music Box" by HenryP-F',
    '"Jack-In-The-Box" by 376136 (TesniE)',
    '"Rocking Horse" by mervemacit',
    '"Creepy Doll" by ew.benji',
    '"Teddy Bear" by Schmoldt5000',
    'These six from Sketchfab, under CC BY 4.0 (creativecommons.org/licenses/by/4.0)',
    'Furniture, props and room textures: Poly Haven (polyhaven.com), CC0',
    'Built with OpenGL 3.3, GLFW, GLAD, GLM, Assimp, stb_image and miniaudio'),
  [string]$LivingRoomImage,
  [string]$BedroomImage,
  [string]$Logo,
  [switch]$PngOnly
)
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot '..\docs\video\cards'
New-Item -ItemType Directory -Force $out | Out-Null
$out = (Resolve-Path $out).Path
$edge = @('C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe', 'C:\Program Files\Microsoft\Edge\Application\msedge.exe') | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $edge) { throw 'Microsoft Edge not found; open the SVGs in a browser and export them instead.' }

# ---------- optional new backgrounds and logo ----------
function Save-Background([string]$src, [string]$dst) {
  Add-Type -AssemblyName System.Drawing
  $img = [System.Drawing.Image]::FromFile((Resolve-Path $src).Path)
  $bmp = New-Object System.Drawing.Bitmap 1920, 1080
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  try {
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $scale = [math]::Max(1920 / $img.Width, 1080 / $img.Height)   # cover: crop, never stretch
    $w = [single]($img.Width * $scale); $h = [single]($img.Height * $scale)
    $g.DrawImage($img, [single]((1920 - $w) / 2), [single]((1080 - $h) / 2), $w, $h)
    $jpeg = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
    $params = New-Object System.Drawing.Imaging.EncoderParameters 1
    $params.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), 85L
    $bmp.Save($dst, $jpeg, $params)
  } finally { $g.Dispose(); $bmp.Dispose(); $img.Dispose() }
  Write-Output ("background {0} ({1:N0} KB)" -f (Split-Path $dst -Leaf), ((Get-Item $dst).Length / 1KB))
}
if ($LivingRoomImage) { Save-Background $LivingRoomImage "$out\bg-living-room.jpg" }
if ($BedroomImage)    { Save-Background $BedroomImage    "$out\bg-bedroom.jpg" }
if ($Logo) { Copy-Item -LiteralPath $Logo -Destination "$out\guc-logo.png" -Force; Write-Output 'logo copied as guc-logo.png' }

if (-not $PngOnly) {
$sans  = "font-family:'Segoe UI',Arial,Helvetica,sans-serif"
$serif = "font-family:Georgia,'Times New Roman',serif"
$bone = '#EFE7DA'; $moon = '#A9C1D9'; $grey = '#B9B2A8'; $blood = '#8E1B1B'
$dot = [string][char]0x00B7   # middle dot; keep this file plain ASCII, or Windows PowerShell 5.1 misreads it

function Esc([string]$s) { [Security.SecurityElement]::Escape($s) }
function T($x, $y, $size, $fill, $text, $extra = '', $family = $sans) {
  "<text x=`"$x`" y=`"$y`" text-anchor=`"middle`" style=`"$family;font-size:${size}px;fill:$fill$extra`">$(Esc $text)</text>"
}
# A title with a dim red glow behind it.
function Title($x, $y, $size, $text, $extra = '') {
  (T $x $y $size $blood $text "$extra;opacity:0.9" $serif).Replace('<text ', '<text filter="url(#glow)" ') + (T $x $y $size $bone $text $extra $serif)
}

# One card: background photo (blurred and darkened), a dark band behind the text, vignette.
function Card([string]$name, [string]$title, [string]$bg, [double]$dim, [int]$blur, [int]$bandTop, [int]$bandBottom, [string]$body) {
  $blurAttr = ''
  if ($blur -gt 0) { $blurAttr = ' filter="url(#soft)"' }
  $svg = @"
<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="1920" height="1080" viewBox="0 0 1920 1080">
<title>Video card: $(Esc $title)</title>
<defs>
<filter id="soft" x="-2%" y="-2%" width="104%" height="104%"><feGaussianBlur stdDeviation="$blur"/></filter>
<filter id="glow" x="-10%" y="-40%" width="120%" height="180%"><feGaussianBlur stdDeviation="14"/></filter>
<radialGradient id="vignette" cx="50%" cy="50%" r="72%"><stop offset="50%" stop-color="#000" stop-opacity="0"/><stop offset="100%" stop-color="#000" stop-opacity="0.9"/></radialGradient>
<linearGradient id="band" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#000" stop-opacity="0"/><stop offset="0.25" stop-color="#000" stop-opacity="0.6"/><stop offset="0.75" stop-color="#000" stop-opacity="0.6"/><stop offset="1" stop-color="#000" stop-opacity="0"/></linearGradient>
</defs>
<rect width="1920" height="1080" fill="#050506"/>
<image href="$bg" xlink:href="$bg" x="0" y="0" width="1920" height="1080" preserveAspectRatio="xMidYMid slice"$blurAttr/>
<rect width="1920" height="1080" fill="#040507" opacity="$dim"/>
<rect x="0" y="$bandTop" width="1920" height="$($bandBottom - $bandTop)" fill="url(#band)"/>
<rect width="1920" height="1080" fill="url(#vignette)"/>
$body
</svg>
"@
  [IO.File]::WriteAllText("$out\$name.svg", $svg, (New-Object System.Text.UTF8Encoding($false)))
  Write-Output "wrote $name.svg"
}

# ---------- 01 university ----------
if (Test-Path "$out\guc-logo.png") {
  $logoPart = @"
<rect x="640" y="200" width="640" height="260" rx="18" fill="#F1ECE3" opacity="0.96"/>
<image href="guc-logo.png" xlink:href="guc-logo.png" x="680" y="235" width="560" height="190" preserveAspectRatio="xMidYMid meet"/>
"@
} else {
  $logoPart = @"
<rect x="760" y="210" width="400" height="250" rx="18" fill="none" stroke="$moon" stroke-width="4" stroke-dasharray="18 12"/>
$(T 960 345 30 $moon 'Official GUC logo')
$(T 960 387 24 $moon '(run with -Logo, or place it here in the editor)')
"@
}
Card '01-university' 'University name and logo' 'bg-living-room.jpg' 0.66 6 520 760 @"
$logoPart
$(T 960 630 92 $bone 'German University in Cairo' ';font-weight:600')
$(T 960 705 44 $moon 'Media Engineering and Technology')
"@

# ---------- 02 course ----------
Card '02-course' 'Course name and semester' 'bg-living-room.jpg' 0.66 6 330 700 @"
$(T 960 450 100 $bone 'DMET 502 Computer Graphics' ';font-weight:600')
$(T 960 550 64 $moon 'Winter 2026')
$(T 960 625 40 $grey 'Prof. Dr. Rimon Elias')
"@

# ---------- 03 project (sharper background: this is the game's first look) ----------
Card '03-project' 'Project name' 'bg-living-room.jpg' 0.42 0 330 720 @"
$(Title 960 500 150 $GameName.ToUpper() ';letter-spacing:16px')
$(T 960 590 52 $moon 'A 3D horror exploration game')
$(T 960 652 36 $grey 'DMET 502 Project 2: 3D World Navigation')
"@

# ---------- 04 students ----------
$rows = New-Object System.Text.StringBuilder
$step = 90; if ($Students.Count -gt 5) { $step = 70 }
for ($i = 0; $i -lt $Students.Count; $i++) { [void]$rows.AppendLine((T 960 (410 + $i * $step) 56 $bone $Students[$i])) }
Card '04-team' 'Students names' 'bg-living-room.jpg' 0.70 6 150 (380 + $Students.Count * $step) @"
$(T 960 250 84 $bone $TeamName ';font-weight:600' $serif)
<rect x="660" y="298" width="600" height="4" rx="2" fill="$blood"/>
$rows
"@

# ---------- 06 thank you, with the credits ----------
# The title, the subtitle and the credits are one block, centred on the card, so any number of credit
# lines fits (CC BY models need their authors named: assets/README.md).
$step = 42; $size = 28
if ($Credits.Count -gt 10) { $step = 34; $size = 24 }
$titleY = [int](540 - (365 + ($Credits.Count - 1) * $step) / 2 + 110)   # the title's baseline
$lines = New-Object System.Text.StringBuilder
for ($i = 0; $i -lt $Credits.Count; $i++) { [void]$lines.AppendLine((T 960 ($titleY + 245 + $i * $step) $size $grey $Credits[$i])) }
Card '06-thank-you' 'Thank you' 'bg-bedroom.jpg' 0.66 6 ($titleY - 210) ($titleY + 335 + $Credits.Count * $step) @"
$(Title 960 $titleY 150 'Thank you')
$(T 960 ($titleY + 85) 40 $moon "$GameName  $dot  DMET 502 Computer Graphics, Winter 2026")
$(T 960 ($titleY + 190) 30 $bone 'CREDITS' ';letter-spacing:6px;font-weight:600')
$lines
"@
}

# ---------- export PNGs with Edge (headless) ----------
# Edge's launcher can return before the screenshot is written, so wait for the file and retry with a fresh profile.
foreach ($svg in Get-ChildItem "$out\*.svg") {
  $png = [IO.Path]::ChangeExtension($svg.FullName, '.png')
  $uri = ([uri]$svg.FullName).AbsoluteUri
  Remove-Item -LiteralPath $png -ErrorAction SilentlyContinue
  for ($try = 1; $try -le 3 -and -not (Test-Path $png); $try++) {
    $edgeProfile = Join-Path $env:TEMP ("edge-card-export-" + [guid]::NewGuid().ToString('N').Substring(0, 8))
    $edgeArgs = "--headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=1 --window-size=1920,1080 --allow-file-access-from-files --user-data-dir=`"$edgeProfile`" `"--screenshot=$png`" `"$uri`""
    Start-Process -FilePath $edge -ArgumentList $edgeArgs -Wait -WindowStyle Hidden | Out-Null
    for ($w = 0; $w -lt 40 -and -not (Test-Path $png); $w++) { Start-Sleep -Milliseconds 500 }
  }
  if (Test-Path $png) { Write-Output ("exported {0} ({1:N0} KB)" -f (Split-Path $png -Leaf), ((Get-Item $png).Length / 1KB)) }
  else { Write-Output "FAILED to export $($svg.Name)" }
}
