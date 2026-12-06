param([switch]$VerifyOnly)
$ErrorActionPreference='Stop'
if($VerifyOnly){'Series media preparation script loaded.';exit 0}
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
function GetTarget([string]$letter){
 if($letter -notmatch '^[A-Z]$'){throw 'Invalid drive.'}
 $d=Get-Partition -DriveLetter $letter|Get-Disk
 $v=Get-Volume -DriveLetter $letter
 if(@($d).Count -ne 1 -or @($v).Count -ne 1 -or $d.IsBoot -or $d.IsSystem -or $d.IsOffline -or $d.IsReadOnly -or $d.BusType -notin @('USB','SD','MMC') -or $v.FileSystem -ne 'NTFS' -or !$d.UniqueId -or !$v.UniqueId -or $letter -eq $PSScriptRoot.Substring(0,1)){throw 'Only writable external NTFS media supported.'}
 [pscustomobject]@{Letter=$letter;Name=$d.FriendlyName;Id=$d.UniqueId;VolumeId=$v.UniqueId;Free=$v.SizeRemaining}
}
$form=New-Object Windows.Forms.Form
$form.Text='Tarasheh Xbox Series X|S - Dev Mode media helper'
$form.ClientSize=New-Object Drawing.Size(650,420)
$form.StartPosition='CenterScreen';$form.MaximizeBox=$false;$form.FormBorderStyle='FixedDialog'
function L($t,$x,$y,$w,$h){$l=New-Object Windows.Forms.Label;$l.Text=$t;$l.Location=New-Object Drawing.Point($x,$y);$l.Size=New-Object Drawing.Size($w,$h);$form.Controls.Add($l);$l}
function B($t,$x,$y,$w,$h){$b=New-Object Windows.Forms.Button;$b.Text=$t;$b.Location=New-Object Drawing.Point($x,$y);$b.Size=New-Object Drawing.Size($w,$h);$form.Controls.Add($b);$b}
$null=L 'Xbox Series X / S - Developer Mode (not Xbox 360)' 20 15 610 30
$null=L '1. Prepare external NTFS media; existing files remain untouched.' 20 52 610 25
$c=New-Object Windows.Forms.ComboBox;$c.Location=New-Object Drawing.Point(20,83);$c.Size=New-Object Drawing.Size(490,28);$c.DropDownStyle='DropDownList';$form.Controls.Add($c)
$refresh=B 'Refresh' 525 80 105 30
$prepare=B 'Create folders' 20 120 610 40
$null=L '2. Activate Dev Mode and enable Device Portal on your console.' 20 180 610 25
$guide=B 'Microsoft deployment guide' 20 207 295 33
$apps=B 'Emulator releases / setup guide' 330 207 300 33
$null=L '3. Enter the HTTPS Device Portal address displayed by Dev Home.' 20 259 610 25
$ip=New-Object Windows.Forms.TextBox;$ip.Location=New-Object Drawing.Point(20,286);$ip.Size=New-Object Drawing.Size(455,27);$form.Controls.Add($ip)
$open=B 'Open Portal' 490 283 140 32
$status=L 'No format. No ACL changes. No app installation until you deploy authorized UWP packages.' 20 342 610 63
$script:targets=@()
function Refresh{
 $c.Items.Clear();$script:targets=@()
 foreach($v in Get-Volume|Where-Object {$_.DriveLetter -and $_.FileSystem -eq 'NTFS'}){
  try{$t=GetTarget ([string]$v.DriveLetter);$script:targets+=$t;$null=$c.Items.Add(("{0}: {1} ({2:N1} GiB free)" -f $t.Letter,$t.Name,($t.Free/1GB)))}catch{}
 }
 $prepare.Enabled=($c.Items.Count -gt 0);if($prepare.Enabled){$c.SelectedIndex=0}
}
$refresh.Add_Click({Refresh})
$prepare.Add_Click({
 try{
  $t=$script:targets[$c.SelectedIndex];$n=GetTarget $t.Letter
  if($n.Id -ne $t.Id -or $n.VolumeId -ne $t.VolumeId){throw 'Target changed.'}
  if([Windows.Forms.MessageBox]::Show("Create folders on $($t.Letter): $($t.Name)?",'Confirm','YesNo','Question') -ne 'Yes'){return}
  $base=$t.Letter+':\'
  $dirs=@('Tarasheh-Series','Tarasheh-Series\ROMs','Tarasheh-Series\BIOS','Tarasheh-Series\Saves','Tarasheh-Series\States','Tarasheh-Series\ROMs\PS1','Tarasheh-Series\ROMs\PS2','Tarasheh-Series\ROMs\PSP','Tarasheh-Series\ROMs\GameCube','Tarasheh-Series\ROMs\Wii','Tarasheh-Series\ROMs\Dreamcast','Tarasheh-Series\ROMs\NES','Tarasheh-Series\ROMs\SNES','Tarasheh-Series\ROMs\N64','Tarasheh-Series\ROMs\GBA','Tarasheh-Series\ROMs\MegaDrive','Tarasheh-Series\ROMs\Arcade')
  foreach($rel in $dirs){
   $n=GetTarget $t.Letter;if($n.Id -ne $t.Id -or $n.VolumeId -ne $t.VolumeId){throw 'Target changed.'}
   $p=Join-Path $base $rel
   if(Test-Path -LiteralPath $p){$f=Get-Item -LiteralPath $p;if(!$f.PSIsContainer -or ($f.Attributes -band [IO.FileAttributes]::ReparsePoint)){throw "Unsafe existing path: $p"}}
   else{[IO.Directory]::CreateDirectory($p)|Out-Null}
  }
  $status.Text='Folders prepared. Install apps via Device Portal; select these folders in each app. USB permissions may need separate setup.'
 }catch{$status.Text=$_.Exception.Message}
})
$guide.Add_Click({Start-Process 'https://learn.microsoft.com/en-us/windows/uwp/packaging/install-universal-windows-apps-with-the-winappdeploycmd-tool'})
$apps.Add_Click({Start-Process 'https://emulationrevival.github.io/xbox-dev-mode/emulators.html'})
$open.Add_Click({
 try{$u=[uri]$ip.Text;if(!$u.IsAbsoluteUri -or $u.Scheme -ne 'https' -or $u.UserInfo -or $u.HostNameType -notin @('IPv4','IPv6')){throw 'Enter the HTTPS IP address shown on your console.'};Start-Process $u.AbsoluteUri}catch{$status.Text=$_.Exception.Message}
})
Refresh
$null=$form.ShowDialog()
