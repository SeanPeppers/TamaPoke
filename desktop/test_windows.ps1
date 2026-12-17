# Starts TamaPoke.exe on a real Windows desktop, uses it with the mouse and takes pictures:
#   desktop/test_windows.ps1 <TamaPoke.exe> <one built with VERSION=desktop-1> <folder for the pictures>
param([string]$Exe, [string]$OldExe, [string]$Pictures)
$ErrorActionPreference = "Stop"
if (-not $env:CI) { throw "Only for GitHub's test machine: it plays with, and deletes, the save of this user" }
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
$closeRed = [System.Drawing.Color]::FromArgb(0xE8, 0x50, 0x3A).ToArgb()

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
$game.WaitForExit()

# An old version replaces itself with the latest release, starts again and keeps the save.
# It begins with a new game, because the round screen opens by itself only then.
Remove-Item $save
$oldHash = (Get-FileHash $OldExe).Hash
Start-Process $OldExe
Start-Sleep 15
$x, $y = Find-Colour (Photo "5-old-version") $closeRed
if (-not $x) { throw "The old version's round screen is not there" }
$middleX = $x - 172; $middleY = $y + 172
Click ($middleX - 60) ($middleY - 60 - 28)
Start-Sleep 2
Move-Mouse $middleX ($middleY - 160)
Set-Button 2
foreach ($i in 1..6) { Move-Mouse $middleX ($middleY - 160 + $i * 45) }
Set-Button 4
Start-Sleep 1
Photo "6-update-button" | Out-Null
Click ($middleX - 74) ($middleY + 127)
foreach ($i in 1..60) {
  Start-Sleep 1
  if ((Test-Path $OldExe) -and (Get-FileHash $OldExe).Hash -ne $oldHash) { break }
}
Start-Sleep 5
Photo "7-updated" | Out-Null
if ((Get-FileHash $OldExe).Hash -eq $oldHash) { throw "The update was not installed" }
$updated = @(Get-Process | Where-Object { $_.Path -eq (Resolve-Path $OldExe).Path })
if ($updated.Count -ne 1) { throw "$($updated.Count) copies run after the update, not 1" }
$backup = Join-Path (Split-Path $save) "save-before-update.bin"
if (-not (Test-Path $save) -or -not (Test-Path $backup)) { throw "The save is not there after the update" }
if (Test-Path (Join-Path (Split-Path $save) "save-damaged.bin")) { throw "The new version could not read the save" }
Stop-Process $updated
"Everything worked"
