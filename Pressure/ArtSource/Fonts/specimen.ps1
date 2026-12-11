# Renders both weights to a PNG. Also proves Windows accepts the TTFs.  specimen.ps1 -Out <png>
param([Parameter(Mandatory)][string]$Out)
Add-Type -AssemblyName System.Drawing
$fonts = Join-Path $PSScriptRoot "..\..\Content\Pressure\Fonts"
$set = New-Object System.Drawing.Text.PrivateFontCollection
$set.AddFontFile((Resolve-Path "$fonts\PressureTech-Solid.ttf").Path)
$set.AddFontFile((Resolve-Path "$fonts\PressureTech-Title.ttf").Path)
$solid = $set.Families | Where-Object Name -like "*Solid"
$title = $set.Families | Where-Object Name -like "*Title"
if (-not $solid -or -not $title) { throw "Windows rejected a font: $($set.Families.Name)" }
$bmp = New-Object System.Drawing.Bitmap 1500, 820
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.Clear([System.Drawing.Color]::FromArgb(14, 16, 22))
$g.TextRenderingHint = "AntiAliasGridFit"
function Add-Line($family, $size, $y, $text) {
    $font = New-Object System.Drawing.Font $family, $size, ([System.Drawing.FontStyle]::Regular), ([System.Drawing.GraphicsUnit]::Pixel)
    $g.DrawString($text, $font, [System.Drawing.Brushes]::White, 30, $y)
}
Add-Line $title 150 20 "PRESSURE"
Add-Line $title 70 200 "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
Add-Line $title 70 290 "0123456789  PAUSED  DEPLOY"
Add-Line $solid 70 400 "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
Add-Line $solid 70 490 "0123456789 .,:;!?'`"-+=/%()[]<>#&@`$*"
Add-Line $solid 30 600 "[E]  START MATCH    WAITING FOR THE HOST TO START    $([char]0x00D7)1.25    RANGE 12.4M"
Add-Line $solid 18 660 "COLLECT REACTOR COMPONENTS  2/3  $([char]0x00B7)  THEN ACTIVATE THE CORE    SUIT INTEGRITY 150 / 150"
Add-Line $solid 12 705 "VESPER SYSTEMS // LIVE COMBAT LINK    HOSTILE SIGNATURE // TRACKED    esc (f10 in the editor) to resume"
Add-Line $solid 9 735 "ACTIVE WEAPON // 01   READY   ENERGY YO-YO // PRIMARY   RELOAD [R]   BMW8 0OD6 5S2Z"
$g.Dispose()
$bmp.Save($Out)
$bmp.Dispose()
