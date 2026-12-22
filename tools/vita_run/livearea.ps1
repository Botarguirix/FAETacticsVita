# Icono y LiveArea propios (sin arte del juego): los dibuja con una letra OFL y los guarda en BMP; livearea.py los pasa a PNG de paleta.
param([string]$Fuentes, [string]$Salida)
Add-Type -AssemblyName System.Drawing
$pf = New-Object System.Drawing.Text.PrivateFontCollection; $pf.AddFontFile((Join-Path $Fuentes 'Pixelify Sans.ttf')); $fam = $pf.Families[0]
New-Item -ItemType Directory -Force $Salida | Out-Null
function Draw-Image($name, $w, $h, $size, $sub, $text) {
  $b = New-Object System.Drawing.Bitmap $w, $h, ([System.Drawing.Imaging.PixelFormat]::Format24bppRgb); $g = [System.Drawing.Graphics]::FromImage($b); $g.TextRenderingHint = 'AntiAlias'
  $steps = 12; for ($i = 0; $i -lt $steps; $i++) { $t = $i / ($steps - 1); $c = [System.Drawing.Color]::FromArgb([int](24 + 40 * $t), [int](20 + 62 * $t), [int](52 + 48 * $t)); $br = New-Object System.Drawing.SolidBrush $c; $g.FillRectangle($br, 0, [int]($h * $i / $steps), $w, [int]($h / $steps) + 2) }
  # rombos de tablero en perspectiva, como un campo tactico
  $cell = [int]($w / 10); $rnd = New-Object System.Random 7
  for ($r = 0; $r -lt 6; $r++) { for ($k = -1; $k -lt 12; $k++) { $x = $k * $cell + ($r % 2) * $cell / 2; $y = $h * 0.66 + $r * $cell / 4; $v = $rnd.Next(0, 3) * 12
    $p = @((New-Object System.Drawing.PointF $x, ($y)), (New-Object System.Drawing.PointF ($x + $cell / 2), ($y - $cell / 4)), (New-Object System.Drawing.PointF ($x + $cell), $y), (New-Object System.Drawing.PointF ($x + $cell / 2), ($y + $cell / 4)))
    $g.FillPolygon((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(70 + $v, 140 + $v, 104 + $v))), [System.Drawing.PointF[]]$p); $g.DrawPolygon((New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(34, 66, 70)), ([math]::Max(1, $w / 480))), [System.Drawing.PointF[]]$p) } }
  $fmt = New-Object System.Drawing.StringFormat; $fmt.Alignment = 'Center'; $fmt.LineAlignment = 'Center'
  $f = New-Object System.Drawing.Font $fam, $size, ([System.Drawing.FontStyle]::Regular), ([System.Drawing.GraphicsUnit]::Pixel); $o = [math]::Max(2, $size / 16)
  $r1 = New-Object System.Drawing.RectangleF 0, 0, $w, ($h * 0.62); $r2 = New-Object System.Drawing.RectangleF $o, $o, $w, ($h * 0.62)
  $g.DrawString($text, $f, (New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(16, 12, 34))), $r2, $fmt); $g.DrawString($text, $f, (New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 224, 138))), $r1, $fmt)
  if ($sub) { $f2 = New-Object System.Drawing.Font $fam, ($size / 3), ([System.Drawing.FontStyle]::Regular), ([System.Drawing.GraphicsUnit]::Pixel); $r3 = New-Object System.Drawing.RectangleF 0, ($h * 0.5), $w, ($size / 2); $g.DrawString($sub, $f2, [System.Drawing.Brushes]::White, $r3, $fmt) }
  $g.Dispose(); $b.Save((Join-Path $Salida "$name.bmp"), [System.Drawing.Imaging.ImageFormat]::Bmp); $b.Dispose()
}
Draw-Image 'icon0' 128 128 40 '' "FAE`nTACTICS".Replace('TACTICS', 'TAC')
Draw-Image 'pic0' 960 544 120 'port para PS Vita' 'Fae Tactics'
Draw-Image 'bg' 840 500 100 'port para PS Vita' 'Fae Tactics'
Draw-Image 'startup' 280 158 44 '' 'Fae Tactics'
