# Starts TamaPoke.exe on a real Windows desktop, uses it with the mouse and takes pictures:
#   desktop/test_windows.ps1 <TamaPoke.exe> <folder for the pictures>
param([string]$Exe, [string]$Pictures)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class Native {
  [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string type, string title);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr window, out Rect r);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint what, int x, int y, uint data, UIntPtr extra);
}
"@
New-Item -ItemType Directory -Force $Pictures | Out-Null
$screen = [System.Windows.Forms.Screen]::PrimaryScreen
function Photo($name) {
  $b = New-Object System.Drawing.Bitmap $screen.Bounds.Width, $screen.Bounds.Height
  [System.Drawing.Graphics]::FromImage($b).CopyFromScreen(0, 0, 0, 0, $b.Size)
  $b.Save((Join-Path $Pictures "$name.png"))
  $b
}
function Move-Mouse($x, $y) { [Native]::SetCursorPos($x, $y) | Out-Null; Start-Sleep -Milliseconds 80 }
function Set-Button($what) { [Native]::mouse_event($what, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 80 }
function Click($x, $y) { Move-Mouse $x $y; Set-Button 2; Set-Button 4 }
function Find-Colour($bitmap, $colour) {  # middle of all the pixels with it
  $sx = 0; $sy = 0; $n = 0
  for ($y = 0; $y -lt $bitmap.Height; $y++) {
    for ($x = 0; $x -lt $bitmap.Width; $x++) {
      if ($bitmap.GetPixel($x, $y).ToArgb() -eq $colour) { $sx += $x; $sy += $y; $n++ }
    }
  }
  if ($n -lt 20) { return $null }
  return @([int]($sx / $n), [int]($sy / $n))
}
$closeRed = 0xFFE8503A - 0x100000000
$alertYellow = 0xFFFFC830 - 0x100000000

$save = Join-Path $env:APPDATA "TamaPoke\save.bin"
$game = Start-Process $Exe -PassThru
Start-Sleep 5
if ($game.HasExited) { throw "It closed by itself, code $($game.ExitCode)" }
$r = New-Object Native+Rect
[Native]::GetWindowRect([Native]::FindWindow("TamaPoke", "TamaPoke"), [ref]$r) | Out-Null
$work = $screen.WorkingArea
"Screen $($screen.Bounds), free of the taskbar $work, window $($r.Left),$($r.Top) $($r.Right),$($r.Bottom)"
if ($r.Bottom -ne $work.Bottom -or $r.Right -ne $work.Right) { throw "The window does not end at the taskbar" }

$x, $y = Find-Colour (Photo "1-first-start") $closeRed
if (-not $x) { throw "The game's round screen is not there" }

# The close button is up and to the right of the middle; the left edge moves the circle.
$middleX = $x - 172; $middleY = $y + 172
Move-Mouse ($middleX - 244) $middleY
Set-Button 2
foreach ($i in 1..5) { Move-Mouse ($middleX - 244 - $i * 12) ($middleY - $i * 12) }
Set-Button 4
Start-Sleep 1
$x2, $y2 = Find-Colour (Photo "2-circle-moved") $closeRed
"Close button went from $x,$y to $x2,$y2"
if ($x2 -ge $x - 30 -or $y2 -ge $y - 30) { throw "The circle did not move" }

Click ($middleX - 60) ($middleY - 60 - 28)  # the first starter
Start-Sleep 2
Photo "3-starter-chosen" | Out-Null
Click $x2 $y2
Start-Sleep 3
$closed = Photo "4-closed"
if (Find-Colour $closed $closeRed) { throw "The circle did not close" }

$game.Refresh()
"Memory $([int]($game.WorkingSet64 / 1MB)) MB, processor $([math]::Round($game.TotalProcessorTime.TotalSeconds, 1)) s"
if (-not (Test-Path $save)) { throw "There is no save" }
Start-Process $Exe -Wait  # a second copy leaves at once
if ($game.HasExited) { throw "The second copy closed the first one" }
Stop-Process $game
"Everything worked"
