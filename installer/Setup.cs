using System;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Windows.Forms;
using Microsoft.Win32;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Collections.Generic;
[assembly: AssemblyTitle("Drift Setup")]
[assembly: AssemblyInformationalVersion("1.0 Preview")]
[assembly: AssemblyVersion("1.0.0.0")]
class Setup {
    // Personal preview. Preserve the registered identity and consent across file rollback.
    const string IdentityVersion="0.11.5";
    const string Display="1.0 Preview";
    const string AppId=@"shell:AppsFolder\Drift.Desktop_sdwnykv89he3t!Drift";
    const string Uninstall=@"Software\Microsoft\Windows\CurrentVersion\Uninstall\DriftDesktop";
    static string Root=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Programs","Drift");
    static string Link=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Programs),"Drift.lnk");
    static string Self=Application.ExecutablePath;
    static string[] Files={"Drift.exe","DriftCapture.exe","Capture-notices.zip","WebView2Loader.dll","WebView2-LICENSE.txt","Drift-Setup.exe","AppxManifest.xml","44.png","50.png","150.png"};
    static string Target(string file){return Path.Combine(Root,file);}
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr FindWindow(string cls,string title);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr hwnd,int msg,IntPtr w,IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out int id);
    static void CloseInstalled(){
        var hwnd=FindWindow("Drift.NativePreview.01","Drift bar");
        if(hwnd==IntPtr.Zero)return;
        int id;GetWindowThreadProcessId(hwnd,out id);
        using(var app=Process.GetProcessById(id)){
            if(!String.Equals(app.MainModule.FileName,Target("Drift.exe"),StringComparison.OrdinalIgnoreCase))
                throw new Exception("Please exit the other copy of Drift first (Ctrl + Alt + Shift + D).");
            if(!PostMessage(hwnd,16,IntPtr.Zero,IntPtr.Zero)||!app.WaitForExit(10000))
                throw new Exception("Please exit Drift and try again.");
        }
    }
    static void Identity(bool remove, bool preflight=false){
        // Windows retains control over package policy and listener consent.
        string script=@"$ErrorActionPreference='Stop';try{
            $root=$env:DriftInstallRoot
            if($env:DriftCheckChannel -eq '1'){
                $other=@(Get-AppxPackage -Name Drift.Desktop | Where-Object { $_.InstallLocation -ne $root -or !$_.IsDevelopmentMode })
                if($other.Count){throw 'Drift is installed through another channel. Update it using the same method, without running classic Setup.'}
                if(Get-AppxPackage -Name Drift.DesktopPreview){throw 'Keep your registered preview separate. Classic Setup has made no changes.'}
                exit 0
            }
            $app=Get-AppxPackage -Name Drift.Desktop | Where-Object { $_.InstallLocation -eq $root }
            " + (remove ? @"if($app){Remove-AppxPackage -Package $app.PackageFullName -PreserveApplicationData}" :
            @"if(!$app -or $app.Version -ne [version]'"+IdentityVersion+@".0'){
                Add-AppxPackage -Register (Join-Path $root 'AppxManifest.xml')
            }
            $app=Get-AppxPackage -Name Drift.Desktop | Where-Object { $_.InstallLocation -eq $root }
            if(!$app -or $app.PackageFamilyName -ne 'Drift.Desktop_sdwnykv89he3t' -or $app.Status -ne 'Ok'){throw 'Identity verification failed.'}
            $manifest=Get-AppxPackageManifest -Package $app.PackageFullName
            if($manifest.Package.Capabilities.Capability.Name -notcontains 'userNotificationListener'){throw 'Missing listener capability.'}
            if($manifest.Package.Applications.Application.Extensions.Extension.StartupTask.TaskId -notcontains 'DriftSignIn'){throw 'Missing sign-in task.'}")+
            @"}catch{[Console]::Error.WriteLine($_.Exception.Message);exit 1}";
        var start=new ProcessStartInfo(Path.Combine(Environment.SystemDirectory,@"WindowsPowerShell\v1.0\powershell.exe"),
            "-NoProfile -NonInteractive -Command \""+script+"\"");
        start.UseShellExecute=false;start.CreateNoWindow=true;start.RedirectStandardError=true;
        start.EnvironmentVariables["DriftInstallRoot"]=Root;
        start.EnvironmentVariables["DriftCheckChannel"]=preflight?"1":"0";
        using(var p=Process.Start(start)){
            string error=p.StandardError.ReadToEnd();p.WaitForExit();
            if(p.ExitCode!=0)throw new Exception(error.Length==0?"Windows could not verify the package.":error.Substring(0,Math.Min(480,error.Length)));
        }
    }
    static bool DeclaresLogin(System.Xml.XmlDocument xml){
        return !(xml.SelectNodes("//*[local-name()='StartupTask']").Count!=1||
               xml.SelectSingleNode("//*[local-name()='Extension' and @Category='windows.startupTask' and @Executable='Drift.exe' and @*[local-name()='Parameters']='--startup']/*[local-name()='StartupTask' and @TaskId='DriftSignIn' and @Enabled='false']")==null);
    }
    static void PreviewUpdate(string id, string arch){
        using(var app=Process.GetProcessById(Int32.Parse(id))){
            var exe=app.MainModule.FileName;
            var folder=Path.GetDirectoryName(exe);
            if(!String.Equals(Path.GetFileName(folder),"RegisteredDrift",StringComparison.OrdinalIgnoreCase) ||
               !String.Equals(Path.GetFileName(exe),"Drift.exe",StringComparison.OrdinalIgnoreCase) ||
               !File.Exists(Path.Combine(folder,"AppxManifest.xml")))throw new Exception("Unrecognized preview installation.");
            // An executable-only update cannot replace the registered manifest.
            // Refuse before closing a working preview if its declaration is missing.
            var manifest=new System.Xml.XmlDocument();
            manifest.XmlResolver=null;
            manifest.Load(Path.Combine(folder,"AppxManifest.xml"));
            if(!DeclaresLogin(manifest))
                throw new Exception("This preview needs a matching package update for Launch at sign-in. No files were replaced. Keep this preview until the full update is available.");
            Root=folder;
            Install(arch,false,true);
        }
    }
    static void Finish(){
        bool registered=false;
        try{Identity(false);registered=true;}
        catch(Exception e){
            MessageBox.Show("Drift is installed, but Windows could not verify package registration for notifications and sign-in. For notification sync without Developer Mode, uninstall this copy and use the signed MSIX from the Drift release page.\n\n"+e.Message,
                "Drift • Notification setup",MessageBoxButtons.OK,MessageBoxIcon.Warning);
        }
        if(registered){
            File.Delete(Link);
            // Do not silently convert legacy startup entries or enable a second route.
            Process.Start(new ProcessStartInfo("explorer.exe",AppId){UseShellExecute=false});return;
        }
        Process.Start(new ProcessStartInfo(Target("Drift.exe")){WorkingDirectory=Root});
    }
    static void Install(string arch,bool test,bool preview=false){
        var payload=preview?new[]{"DriftCapture.exe","Capture-notices.zip","Drift.exe"}:Files;
        bool reopen=false;
        Directory.CreateDirectory(Root);
        string stage=Target(Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(stage);
        var done=new List<string>();
        bool keepStage=false;
        try {
            using(var zip=new ZipArchive(Assembly.GetExecutingAssembly().GetManifestResourceStream("payload"))){
                foreach(string f in payload){
                    string output=Path.Combine(stage,f);
                    if(f=="Drift-Setup.exe") File.Copy(Self,output);
                    else using(var input=zip.GetEntry(arch+"/"+f).Open())
                         using(var file=File.Create(output))input.CopyTo(file);
                }
            }
            if(!test){CloseInstalled();reopen=preview;}
            foreach(string f in payload){
                string src=Path.Combine(stage,f);
                if(File.Exists(Target(f)))File.Replace(src,Target(f),Path.Combine(stage,f+".old"));
                else File.Move(src,Target(f));
                done.Add(f);
            }
            if(preview){
                if(File.Exists(Path.Combine(stage,"Drift.exe.old")))
                    File.Copy(Path.Combine(stage,"Drift.exe.old"),Target("Drift.previous.exe"),true);
            }else if(!test){
                string oldSetup=Path.Combine(stage,"Drift-Setup.exe.old");
                string previous=Target(@"Previous\Drift-Setup.exe");
                if(File.Exists(oldSetup)&&!String.Equals(Self,previous,StringComparison.OrdinalIgnoreCase)&&
                   FileVersionInfo.GetVersionInfo(oldSetup).FileVersion!=FileVersionInfo.GetVersionInfo(Self).FileVersion){
                    Directory.CreateDirectory(Target("Previous"));
                    File.Copy(oldSetup,previous,true);
                }
                dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
                dynamic shortcut=shell.CreateShortcut(Link);
                shortcut.TargetPath=Target("Drift.exe");shortcut.WorkingDirectory=Root;shortcut.Save();
                using(var key=Registry.CurrentUser.CreateSubKey(Uninstall)){
                    key.SetValue("DisplayName","Drift");key.SetValue("DisplayVersion",Display);
                    key.SetValue("DisplayIcon",Target("Drift.exe"));key.SetValue("InstallLocation",Root);
                    key.SetValue("UninstallString","\""+Target("Drift-Setup.exe")+"\" /remove");
                    key.SetValue("URLInfoAbout","https://github.com/Pabschmir/Drift");
                }
            }
        }catch{
            // Keep all remaining originals if restoring a locked target also fails.
            keepStage=true;
            foreach(string f in done){
                string old=Path.Combine(stage,f+".old");
                if(File.Exists(old)) File.Replace(old,Target(f),null);
                else File.Delete(Target(f));
            }
            keepStage=false;
            throw;
        }finally{
            if(!keepStage){
                foreach(string f in payload){File.Delete(Path.Combine(stage,f));File.Delete(Path.Combine(stage,f+".old"));}
                Directory.Delete(stage);
            }
            if(reopen)Process.Start(new ProcessStartInfo("explorer.exe",@"shell:AppsFolder\Drift.DesktopPreview_sdwnykv89he3t!Drift"){UseShellExecute=false});
        }
    }
    static void Remove(){
        CloseInstalled();
        if(File.Exists(Target("AppxManifest.xml")))Identity(true);
        using(var run=Registry.CurrentUser.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Run",true)){
            if(run!=null&&((run.GetValue("Drift") as string)=="\""+Target("Drift.exe")+"\" --startup"||(run.GetValue("Drift") as string)=="\""+Target("Drift.exe")+"\""||(run.GetValue("Drift") as string)=="explorer.exe "+AppId))run.DeleteValue("Drift");
        }
        File.Delete(Link);
        RemoveFiles();
        Registry.CurrentUser.DeleteSubKey(Uninstall,false);
        if(Directory.GetFileSystemEntries(Root).Length==0)Directory.Delete(Root);
    }
    static void RemoveFiles(){
        if(File.Exists(Target(@"Previous\Drift-Setup.exe")))File.Delete(Target(@"Previous\Drift-Setup.exe"));
        if(Directory.Exists(Target("Previous"))&&Directory.GetFileSystemEntries(Target("Previous")).Length==0)
            Directory.Delete(Target("Previous"));
        foreach(string f in Files){
            if(String.Equals(Self,Target(f),StringComparison.OrdinalIgnoreCase))
                File.Move(Self,Path.Combine(Path.GetTempPath(),"Drift-removed-"+Guid.NewGuid()+".exe"));
            else File.Delete(Target(f));
        }
    }
    static void Check(){
        Root=Path.Combine(Path.GetTempPath(),"Drift-Check-"+Guid.NewGuid());
        Directory.CreateDirectory(Root);
        Install("x64",true);
        if(File.Exists(Target("Drift.ini")))throw new Exception("Fresh profile seeded by installer");
        File.WriteAllText(Target("Drift.ini"),"preserve");
        // Simulate a file locked part-way through an upgrade and check reversal.
        File.WriteAllText(Target("Drift.exe"),"previous");
        bool stopped=false;
        using(var locked=File.Open(Target("WebView2Loader.dll"),FileMode.Open,FileAccess.Read,FileShare.None)){
            try{Install("x64",true);}catch(IOException){stopped=true;}
        }
        if(!stopped||File.ReadAllText(Target("Drift.exe"))!="previous")throw new Exception("Rollback failed");
        Directory.CreateDirectory(Target("Quick Notes"));
        File.WriteAllText(Target(@"Quick Notes\9.json"),"{\"title\":\"preserve\"}");
        File.WriteAllText(Target("Drift-notes.txt"),"legacy");
        foreach(string arch in new[]{"x64"}){
            Install(arch,true);Install(arch,true);
            var xml=new System.Xml.XmlDocument();xml.Load(Target("AppxManifest.xml"));
            var identity=xml.SelectSingleNode("//*[local-name()='Identity']");
            if(identity.Attributes["ProcessorArchitecture"].Value!=arch||identity.Attributes["Version"].Value!=IdentityVersion+".0"||
               xml.SelectSingleNode("//*[local-name()='Capability' and @Name='userNotificationListener']")==null||
               !DeclaresLogin(xml))
                throw new Exception("Invalid Windows identity");
            var task=xml.SelectSingleNode("//*[local-name()='StartupTask']");
            task.ParentNode.RemoveChild(task);
            if(DeclaresLogin(xml))throw new Exception("Legacy preview accepted");
            foreach(string png in new[]{"44.png","50.png","150.png"})if(new FileInfo(Target(png)).Length<64)throw new Exception("Missing package art");
            using(var notices=new ZipArchive(File.OpenRead(Target("Capture-notices.zip"))))
                foreach(string name in new[]{"Crust-MIT.txt","THIRD-PARTY.md","DEPENDENCIES.md","Rust-library.zip","windows-license-mit.txt","unicode-ident-LICENSE-UNICODE.txt","proc-macro2-LICENSE-MIT.txt"})
                    if(notices.GetEntry("notices/"+name)==null)throw new Exception("Missing capture notice");
            foreach(string f in new[]{"Drift.exe","DriftCapture.exe","WebView2Loader.dll"})
            using(var r=new BinaryReader(File.OpenRead(Target(f)))){
                r.BaseStream.Position=60;int pos=r.ReadInt32();r.BaseStream.Position=pos+4;
                if(r.ReadUInt16()!=(arch=="x64"?0x8664:0xaa64))throw new Exception("Architecture mismatch");
            }
            if(File.ReadAllText(Target("Drift.ini"))!="preserve")throw new Exception("Settings changed");
            if(File.ReadAllText(Target(@"Quick Notes\9.json"))!="{\"title\":\"preserve\"}" ||
               File.ReadAllText(Target("Drift-notes.txt"))!="legacy")throw new Exception("Notes changed");
        }
        File.Delete(Target("DriftCapture.exe"));
        File.Delete(Target("Capture-notices.zip"));
        string previewManifest=File.ReadAllText(Target("AppxManifest.xml"));
        Install("x64",true,true);
        if(!File.Exists(Target("DriftCapture.exe"))||!File.Exists(Target("Capture-notices.zip"))||
           File.ReadAllText(Target("AppxManifest.xml"))!=previewManifest)throw new Exception("Preview upgrade failed");
        File.Delete(Target("Drift.previous.exe"));
        RemoveFiles();
        if(File.Exists(Target("DriftCapture.exe"))||File.Exists(Target("Capture-notices.zip")))throw new Exception("Helper left behind");
        if(File.ReadAllText(Target("Drift.ini"))!="preserve"||
           File.ReadAllText(Target(@"Quick Notes\9.json"))!="{\"title\":\"preserve\"}"||
           File.ReadAllText(Target("Drift-notes.txt"))!="legacy")throw new Exception("Uninstall changed user data");
        Install("x64",true);
        Directory.CreateDirectory(Target("Previous"));
        File.Copy(Self,Target(@"Previous\Drift-Setup.exe"));
        RemoveFiles();
        if(Directory.Exists(Target("Previous")))throw new Exception("Obsolete installer left behind");
        File.Delete(Target(@"Quick Notes\9.json"));Directory.Delete(Target("Quick Notes"));
        File.Delete(Target("Drift-notes.txt"));File.Delete(Target("Drift.ini"));Directory.Delete(Root);
    }
    [STAThread] static int Main(string[] args){
        bool test=args.Length==1&&args[0]=="/check";
        try{
            if(test){Check();return 0;}
            using(var gate=new System.Threading.Mutex(false,@"Local\Drift-Setup-01")){
                try{
                    if(!gate.WaitOne(0))throw new Exception("Another Drift installer is already running.");
                }catch(System.Threading.AbandonedMutexException){}
                try{return Run(args);}finally{gate.ReleaseMutex();}
            }
        }catch(Exception e){
            if(!test)MessageBox.Show(e.Message,"Drift Setup",MessageBoxButtons.OK,MessageBoxIcon.Error);
            else Console.Error.WriteLine(e.ToString());
            return 1;
        }
    }
    static int Run(string[] args){
            Application.EnableVisualStyles();
            if(args.Length==1&&args[0]=="/register"){
                if(MessageBox.Show("Restart Drift and retry Windows notification setup? Windows controls access to your notifications.",
                    "Drift",MessageBoxButtons.YesNo)==DialogResult.Yes){Identity(false,true);CloseInstalled();Finish();}
                return 0;
            }
            bool remove=args.Length==1&&args[0]=="/remove";
            bool update=File.Exists(Target("Drift.exe"));
            string text=remove?"Uninstall Drift? Your preferences and pins will be kept.":
                (update?"Update Drift to "+Display+"? Drift will restart and keep your settings.":"Install Drift "+Display+" for your Windows account and add it to Start?")+
                "\n\n"+Root+"\n\nSetup will register Drift for notifications and optional sign-in. Sign-in stays off on a fresh install. You can decline the Windows permission prompt.\n\nStart can suggest sites from Zen. Questions can fetch previews from Wikipedia. Both are optional in Settings.";
            bool automatic=args.Length==1&&args[0]=="/update"&&update;
            bool preview=args.Length==2&&args[0]=="/preview-update";
            if(!automatic&&!preview&&MessageBox.Show(text,"Drift Setup",MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return 0;
            if(remove){Remove();return 0;}
            string cpu=Environment.GetEnvironmentVariable("PROCESSOR_ARCHITEW6432")??Environment.GetEnvironmentVariable("PROCESSOR_ARCHITECTURE");
            if(!String.Equals(cpu,"AMD64",StringComparison.OrdinalIgnoreCase))throw new Exception("This personal preview requires x64 Windows.");
            string arch="x64";
            if(preview){PreviewUpdate(args[1],arch);return 0;}
            Identity(false,true);
            Install(arch,false);
            Finish();return 0;
    }
}
