param([switch]$SelfTest)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression,System.IO.Compression.FileSystem
function PackageInfo([string]$path){
 $f=Get-Item -LiteralPath $path
 if($f.PSIsContainer -or $f.Extension -notin @('.appx','.appxbundle','.msix','.msixbundle')){throw 'Select an APPX/MSIX package.'}
 $zip=[IO.Compression.ZipFile]::OpenRead($f.FullName)
 try{
  $entry=$zip.GetEntry('AppxManifest.xml')
  if(!$entry){$entry=$zip.GetEntry('AppxMetadata/AppxBundleManifest.xml')}
  if(!$entry -or $entry.Length -gt 4MB){throw 'Missing or invalid package manifest.'}
  $reader=$null;$stream=$entry.Open()
  try{
   $settings=New-Object Xml.XmlReaderSettings
   $settings.DtdProcessing=[Xml.DtdProcessing]::Prohibit;$settings.XmlResolver=$null;$settings.MaxCharactersInDocument=4194304
   $reader=[Xml.XmlReader]::Create($stream,$settings)
   $xml=New-Object Xml.XmlDocument;$xml.XmlResolver=$null;$xml.Load($reader)
  }finally{if($reader){$reader.Dispose()};$stream.Dispose()}
  $id=$xml.SelectSingleNode("/*/*[local-name()='Identity']")
  if(!$id){throw 'Package identity missing.'}
  $arch=@()
  if($id.GetAttribute('ProcessorArchitecture')){$arch+= $id.GetAttribute('ProcessorArchitecture')}
  foreach($n in $xml.SelectNodes("//*[local-name()='Package' and @Architecture]")){$arch+=$n.GetAttribute('Architecture')}
  $arch=@($arch|Sort-Object -Unique)
  if($arch.Count -and !($arch|Where-Object {$_ -in @('x64','neutral')})){throw ('Incompatible architecture: '+($arch -join ', '))}
  [pscustomobject]@{Path=$f.FullName;Name=$id.GetAttribute('Name');Version=$id.GetAttribute('Version');Architecture=($arch -join ', ');Bytes=$f.Length;SHA256=(Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash;Dependencies=@($xml.SelectNodes("//*[local-name()='PackageDependency']")|ForEach-Object {$_.GetAttribute('Name')})}
 }finally{$zip.Dispose()}
}
function FindSdk{
 $cmd=Get-Command WinAppDeployCmd.exe -ErrorAction SilentlyContinue
 if($cmd){return $cmd.Source}
 $roots=@((Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits\10\bin'),(Join-Path ([Environment]::GetFolderPath('ProgramFiles')) 'Windows Kits\10\bin'))
 foreach($r in $roots){if(Test-Path -LiteralPath $r){$f=Get-ChildItem -LiteralPath $r -Filter WinAppDeployCmd.exe -Recurse -File -ErrorAction SilentlyContinue|Sort-Object FullName -Descending|Select-Object -First 1;if($f){return $f.FullName}}}
}
if($SelfTest){
 $dir=Join-Path ([IO.Path]::GetTempPath()) ('TarashehPkgTest-'+[Guid]::NewGuid().ToString('N'))
 [IO.Directory]::CreateDirectory($dir)|Out-Null
 try{
  $fixture=Join-Path $dir 'fixture.appx'
  $z=[IO.Compression.ZipFile]::Open($fixture,[IO.Compression.ZipArchiveMode]::Create)
  try{$e=$z.CreateEntry('AppxManifest.xml');$w=New-Object IO.StreamWriter($e.Open());try{$w.Write('<Package xmlns="http://schemas.microsoft.com/appx/manifest/foundation/windows10"><Identity Name="Tarasheh.Test" Publisher="CN=Test" Version="1.0.0.0" ProcessorArchitecture="x64"/><Dependencies><PackageDependency Name="Test.Framework"/></Dependencies></Package>')}finally{$w.Dispose()}}finally{$z.Dispose()}
  $p=PackageInfo $fixture
  if($p.Name -ne 'Tarasheh.Test' -or $p.Architecture -ne 'x64' -or $p.Dependencies[0] -ne 'Test.Framework' -or $p.SHA256.Length -ne 64){throw 'Fixture test failed'}
  'PASS: APPX manifest, architecture, dependency and SHA256 parsing.'
  $sdk=FindSdk;if($sdk){'SDK: '+$sdk}else{'SDK not installed; Device Portal fallback available.'}
 }finally{Remove-Item -LiteralPath $dir -Recurse -Force}
 exit 0
}
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$form=New-Object Windows.Forms.Form
$form.Text='Tarasheh Xbox Series X|S - UWP deployment'
$form.ClientSize=New-Object Drawing.Size(720,550);$form.StartPosition='CenterScreen';$form.MaximizeBox=$false;$form.FormBorderStyle='FixedDialog'
function L($t,$x,$y,$w,$h){$l=New-Object Windows.Forms.Label;$l.Text=$t;$l.Location=New-Object Drawing.Point($x,$y);$l.Size=New-Object Drawing.Size($w,$h);$form.Controls.Add($l);$l}
function B($t,$x,$y,$w,$h){$b=New-Object Windows.Forms.Button;$b.Text=$t;$b.Location=New-Object Drawing.Point($x,$y);$b.Size=New-Object Drawing.Size($w,$h);$form.Controls.Add($b);$b}
function T($x,$y,$w){$t=New-Object Windows.Forms.TextBox;$t.Location=New-Object Drawing.Point($x,$y);$t.Size=New-Object Drawing.Size($w,26);$form.Controls.Add($t);$t}
$null=L 'Official Developer Mode deployment | Xbox Series X / S' 20 16 680 30
$null=L 'Console IP address (as shown in Dev Home):' 20 48 680 22
$ip=T 20 74 280
$null=L 'Pairing PIN (only if the console requests one):' 320 48 380 22
$pin=T 320 74 200;$pin.UseSystemPasswordChar=$true
$portal=B 'Device Portal' 535 70 165 32
$choose=B 'Select app package' 20 120 680 35
$info=L 'No package selected.' 20 162 680 63
$dep=B 'Select dependency packages (optional)' 20 237 680 32
$depInfo=L 'No dependencies selected.' 20 277 680 55
$install=B 'Validate and deploy using Windows SDK' 20 342 680 42
$install.BackColor=[Drawing.Color]::FromArgb(31,113,70);$install.ForeColor=[Drawing.Color]::White;$install.FlatStyle='Flat'
$sdkInfo=L '' 20 396 680 42
$status=L 'Select a trusted Xbox-compatible UWP package. No automatic download or signature bypass.' 20 445 680 90
$script:app=$null;$script:deps=@();$script:sdk=FindSdk;$script:busy=$false
if($script:sdk){$sdkInfo.Text='Windows SDK deployment tool detected.'}else{$sdkInfo.Text='Windows SDK missing. Use Device Portal or install SDK from Microsoft.';$install.Enabled=$false}
function GetIP{
 $a=$null
 if(![Net.IPAddress]::TryParse($ip.Text.Trim(),[ref]$a) -or $a.AddressFamily -ne [Net.Sockets.AddressFamily]::InterNetwork -or [Net.IPAddress]::IsLoopback($a)){throw 'Enter the console IPv4 address.'}
 $a.ToString()
}
function Pick($multi){
 $d=New-Object Windows.Forms.OpenFileDialog
 $d.Filter='UWP packages|*.appx;*.appxbundle;*.msix;*.msixbundle';$d.Multiselect=$multi;$d.CheckFileExists=$true
 if($d.ShowDialog() -eq 'OK'){$d.FileNames}
 $d.Dispose()
}
$choose.Add_Click({try{$files=@(Pick $false);if(!$files.Count){return};$script:app=PackageInfo $files[0];$info.Text=("{0} | v{1} | {2} | {3:N1} MiB" -f $script:app.Name,$script:app.Version,$script:app.Architecture,($script:app.Bytes/1MB));$status.Text='Declared dependencies: '+($script:app.Dependencies -join ', ')}catch{$script:app=$null;$info.Text=$_.Exception.Message}})
$dep.Add_Click({try{$files=@(Pick $true);if(!$files.Count){return};$script:deps=@($files|ForEach-Object {PackageInfo $_});$depInfo.Text=($script:deps|ForEach-Object {$_.Name+' '+$_.Version}) -join '; '}catch{$script:deps=@();$depInfo.Text=$_.Exception.Message}})
$portal.Add_Click({try{$address=GetIP;Start-Process ('https://'+$address+':11443')}catch{$status.Text=$_.Exception.Message}})
$form.Add_FormClosing({param($sender,$eventArgs)if($script:busy){$eventArgs.Cancel=$true}})
$install.Add_Click({
 try{
  if(!$script:app){throw 'Select an application package.'}
  $address=GetIP
  $pair=$pin.Text.Trim()
  if($pair -and $pair -notmatch '^[A-Za-z0-9]{4,16}$'){throw 'Invalid pairing PIN.'}
  if(!$script:sdk){throw 'Windows SDK required.'}
  foreach($p in @($script:app)+$script:deps){if((PackageInfo $p.Path).SHA256 -ne $p.SHA256){throw 'Package changed after selection.'}}
  if([Windows.Forms.MessageBox]::Show("Deploy $($script:app.Name) to Xbox $address with $($script:deps.Count) dependency packages? Only continue for packages you trust.",'Confirm deployment','YesNo','Question') -ne 'Yes'){return}
  $script:busy=$true;$install.Enabled=$false;$choose.Enabled=$false;$dep.Enabled=$false;$status.Text='Deploying through Microsoft WinAppDeployCmd...';$form.Refresh()
  $args=@('install','-file',$script:app.Path,'-ip',$address)
  if($pair){$args+=@('-pin',$pair)}
  if($script:deps.Count){$args+='-dependency';$args+=@($script:deps|ForEach-Object {$_.Path})}
  & $script:sdk @args | Out-Null
  $code=$LASTEXITCODE
  $pin.Clear();$pair=$null;$args=$null
  if($code -ne 0){throw "Deployment tool returned exit code $code. Check Dev Mode, network, dependencies and certificate trust; use Device Portal for details."}
  $status.Text='Microsoft deployment command succeeded. Verify the app appears in Dev Home and launches on the console.'
 }catch{$status.Text=$_.Exception.Message}finally{$pin.Clear();$script:busy=$false;$install.Enabled=($null -ne $script:sdk);$choose.Enabled=$true;$dep.Enabled=$true}
})
$null=$form.ShowDialog()
