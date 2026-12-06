param([switch]$VerifyPackage)
$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$payload=Join-Path $root 'Payload'
function Hash([string]$p){(Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash}
function SafePath([string]$base,[string]$rel){
 if([string]::IsNullOrWhiteSpace($rel) -or [IO.Path]::IsPathRooted($rel) -or $rel -match '(^|[\\/])\.\.([\\/]|$)|:'){throw "Unsafe relative path: $rel"}
 $prefix=[IO.Path]::GetFullPath($base).TrimEnd('\')+'\'
 $p=[IO.Path]::GetFullPath((Join-Path $prefix $rel))
 if(!$p.StartsWith($prefix,[StringComparison]::OrdinalIgnoreCase)){throw "Path escapes root: $rel"}
 $p
}
function ReadPackage{
 if(!(Test-Path -LiteralPath $payload -PathType Container)){throw 'Payload folder is missing. Prepare the local offline bundle first.'}
 $rows=@(Import-Csv -LiteralPath (Join-Path $root 'manifest.csv'))
 if(!$rows.Count){throw 'Empty manifest.'}
 $seen=@{}
 foreach($r in $rows){
  $p=SafePath $payload $r.Path
  if($seen.ContainsKey($p)){throw "Duplicate manifest path: $p"}
  $seen[$p]=1
  if($r.SHA256 -notmatch '^[a-fA-F0-9]{64}$' -or [long]$r.Bytes -lt 0 -or [long]$r.Bytes -gt 4294967295){throw "Invalid manifest: $($r.Path)"}
  $f=Get-Item -LiteralPath $p
  if($f.PSIsContainer -or ($f.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $f.Length -ne [long]$r.Bytes -or (Hash $p) -ne $r.SHA256){throw "Package integrity failed: $($r.Path)"}
 }
 $dirs=@(Get-Content -LiteralPath (Join-Path $root 'directories.txt')|Where-Object {$_.Trim()})
 foreach($dir in $dirs){$null=SafePath $payload $dir}
 if(Get-ChildItem -LiteralPath $payload -Recurse -Force | Where-Object {$_.Attributes -band [IO.FileAttributes]::ReparsePoint}){throw 'Package contains a filesystem link.'}
 [pscustomobject]@{Rows=$rows;Directories=$dirs}
}
if($VerifyPackage){$p=ReadPackage;Write-Output ("PASS: "+$p.Rows.Count+" verified files; "+$p.Directories.Count+" directories");exit 0}
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
function Target([string]$letter){
 if($letter -notmatch '^[A-Z]$'){throw 'Invalid drive.'}
 $disk=Get-Partition -DriveLetter $letter | Get-Disk
 $vol=Get-Volume -DriveLetter $letter
 if(@($disk).Count -ne 1 -or @($vol).Count -ne 1){throw 'Cannot uniquely identify target.'}
 if($disk.IsBoot -or $disk.IsSystem -or $disk.IsReadOnly -or $disk.IsOffline -or $disk.BusType -notin @('USB','SD','MMC') -or $disk.PartitionStyle -ne 'MBR' -or $vol.FileSystem -ne 'FAT32'){throw 'Only online, writable, non-system USB/SD/MMC disks with MBR and FAT32 are supported.'}
 if([string]::IsNullOrWhiteSpace($disk.UniqueId) -or [string]::IsNullOrWhiteSpace($vol.UniqueId)){throw 'Missing stable disk or volume ID.'}
 if($letter -eq $root.Substring(0,1) -or $letter -eq $env:SystemDrive.Substring(0,1)){throw 'Source/system drive refused.'}
 [pscustomobject]@{Letter=$letter;Root=($letter+':\');DiskId=$disk.UniqueId;VolumeId=$vol.UniqueId;Number=$disk.Number;Name=$disk.FriendlyName;Free=[long]$vol.SizeRemaining}
}
function SameTarget($t){
 $n=Target $t.Letter
 if($n.Number -ne $t.Number -or $n.DiskId -ne $t.DiskId -or $n.VolumeId -ne $t.VolumeId){throw 'Target disk changed; stopped.'}
}
$form=New-Object Windows.Forms.Form
$form.Text='Tarasheh Xbox 360 | Offline Installer'
$form.ClientSize=New-Object Drawing.Size(625,385)
$form.StartPosition='CenterScreen'
$form.FormBorderStyle='FixedDialog';$form.MaximizeBox=$false
$form.BackColor=[Drawing.Color]::FromArgb(245,248,250)
function Label($text,$x,$y,$w,$h,$size=10){
 $l=New-Object Windows.Forms.Label;$l.Text=$text;$l.Location=New-Object Drawing.Point($x,$y);$l.Size=New-Object Drawing.Size($w,$h);$l.Font=New-Object Drawing.Font('Segoe UI',$size);$form.Controls.Add($l);$l
}
function Button($text,$x,$y,$w,$h){
 $b=New-Object Windows.Forms.Button;$b.Text=$text;$b.Location=New-Object Drawing.Point($x,$y);$b.Size=New-Object Drawing.Size($w,$h);$b.Font=New-Object Drawing.Font('Segoe UI',10);$form.Controls.Add($b);$b
}
$null=Label 'TARASHEH  /  XBOX 360' 20 18 585 32 19
$null=Label 'Offline package | Select a preformatted FAT32 USB drive or memory card.' 20 60 585 30
$combo=New-Object Windows.Forms.ComboBox;$combo.Location=New-Object Drawing.Point(20,100);$combo.Size=New-Object Drawing.Size(470,32);$combo.DropDownStyle='DropDownList';$combo.Font=New-Object Drawing.Font('Segoe UI',10);$form.Controls.Add($combo)
$refresh=Button 'Refresh' 505 97 100 30
$go=Button 'Install / Repair' 20 151 585 42
$go.BackColor=[Drawing.Color]::FromArgb(31,113,70);$go.ForeColor=[Drawing.Color]::White;$go.FlatStyle='Flat'
$bar=New-Object Windows.Forms.ProgressBar;$bar.Location=New-Object Drawing.Point(20,212);$bar.Size=New-Object Drawing.Size(585,22);$form.Controls.Add($bar)
$status=Label 'No format. No deletion. Different existing files are preserved.' 20 246 585 45
$null=Label 'Aurora: a new drive may need a one-time Content Paths setup on the console. Salvia ROM paths are preconfigured; PSP USB0 path is preset.' 20 300 585 65
$script:busy=$false;$script:targets=@()
function RefreshTargets{
 $combo.Items.Clear();$script:targets=@()
 foreach($v in Get-Volume|Where-Object {$_.DriveLetter -and $_.FileSystem -eq 'FAT32'}){
  try{$t=Target ([string]$v.DriveLetter);$script:targets+= $t;$null=$combo.Items.Add(("{0}:   {1}   ({2:N1} GiB free)" -f $t.Letter,$t.Name,($t.Free/1GB)))}catch{}
 }
 if($combo.Items.Count){$combo.SelectedIndex=0;$go.Enabled=$true}else{$go.Enabled=$false;$status.Text='No eligible device. Connect a writable MBR/FAT32 USB/SD device and click Refresh.'}
}
$refresh.Add_Click({RefreshTargets})
$form.Add_FormClosing({param($sender,$eventArgs)if($script:busy){$eventArgs.Cancel=$true}})
$go.Add_Click({
 if($combo.SelectedIndex -lt 0 -or $script:busy){return}
 $t=$script:targets[$combo.SelectedIndex]
 if([Windows.Forms.MessageBox]::Show("Install the offline bundle on $($t.Root) ($($t.Name))? Existing games and different files will be preserved.",'Confirm destination','YesNo','Question') -ne 'Yes'){return}
 $script:busy=$true;$go.Enabled=$false;$refresh.Enabled=$false;$combo.Enabled=$false;$bar.Value=0
 $log=Join-Path $root ('Install-'+(Get-Date -Format yyyyMMdd-HHmmss)+'.log')
 try{
  $status.Text='Checking offline package hashes...';$form.Refresh()
  SameTarget $t;$package=ReadPackage
  $needed=[long]0;$todo=@();$conflicts=@();$same=0
  foreach($r in $package.Rows){
   $dst=SafePath $t.Root $r.Path
   if(Test-Path -LiteralPath $dst){
    if(!(Test-Path -LiteralPath $dst -PathType Leaf)){throw "Destination path is a directory: $dst"}
    if((Hash $dst) -eq $r.SHA256){$same++}else{$conflicts+=$r.Path}
   }else{$todo+=$r;$needed+=[long]$r.Bytes+65536}
   $parent=Split-Path -Parent $dst
   while($parent -and $parent.TrimEnd('\') -ne $t.Root.TrimEnd('\')){
    if(Test-Path -LiteralPath $parent -PathType Leaf){throw "Destination parent is a file: $parent"}
    $parent=Split-Path -Parent $parent
   }
  }
  $current=Target $t.Letter;SameTarget $t
  if($current.Free -lt ($needed+64MB)){throw 'Insufficient free space.'}
  foreach($dir in $package.Directories){
   $dst=SafePath $t.Root $dir
   if(Test-Path -LiteralPath $dst -PathType Leaf){throw "Directory conflict: $dst"}
  }
  $bar.Maximum=[Math]::Max(1,$todo.Count);$done=0
  foreach($r in $todo){
   SameTarget $t
   $src=SafePath $payload $r.Path;$dst=SafePath $t.Root $r.Path
   [IO.Directory]::CreateDirectory((Split-Path -Parent $dst))|Out-Null
   $tmp=$dst+'.tarasheh-'+[Guid]::NewGuid().ToString('N')+'.part'
   try{
    $inputStream=[IO.File]::OpenRead($src)
    try{
     $outputStream=New-Object IO.FileStream($tmp,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
     try{$inputStream.CopyTo($outputStream,1048576);$outputStream.Flush($true)}finally{$outputStream.Dispose()}
    }finally{$inputStream.Dispose()}
    if((Hash $tmp) -ne $r.SHA256){throw "Copy checksum mismatch: $($r.Path)"}
    SameTarget $t
    [IO.File]::Move($tmp,$dst)
   }catch{
    try{SameTarget $t;if(Test-Path -LiteralPath $tmp){[IO.File]::Delete($tmp)}}catch{}
    throw
   }
   $done++;$bar.Value=$done;$status.Text=("Verified {0}/{1}: {2}" -f $done,$todo.Count,$r.Path);$form.Refresh()
  }
  SameTarget $t
  foreach($dir in $package.Directories){[IO.Directory]::CreateDirectory((SafePath $t.Root $dir))|Out-Null}
  foreach($r in $package.Rows){if($r.Path -notin $conflicts){if((Hash (SafePath $t.Root $r.Path)) -ne $r.SHA256){throw "Final verification failed: $($r.Path)"}}}
  $msg="Copied and verified: $done. Already identical: $same. Different files preserved: $($conflicts.Count)."
  @($msg)+$conflicts|Set-Content -LiteralPath $log -Encoding UTF8
  $bar.Value=$bar.Maximum;$status.Text=$msg
  if($conflicts.Count){$null=[Windows.Forms.MessageBox]::Show($msg+" Review the local install log before using the device.",'Completed with differences','OK','Warning')}
  else{$null=[Windows.Forms.MessageBox]::Show($msg+" Safely eject the device. Configure Aurora Content Paths once if needed.",'Installation verified','OK','Information')}
 }catch{
  $status.Text='Stopped: '+$_.Exception.Message
  $status.Text|Set-Content -LiteralPath $log -Encoding UTF8
  $null=[Windows.Forms.MessageBox]::Show($status.Text,'Installation stopped','OK','Error')
 }finally{$script:busy=$false;$go.Enabled=$true;$refresh.Enabled=$true;$combo.Enabled=$true}
})
RefreshTargets
$null=$form.ShowDialog()
