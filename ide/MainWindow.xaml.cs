using System;
using System.ComponentModel;
using System.IO;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using ThemeLibrary;
using WinCC.Build;
using WinCC.Debugger;
using WinCC.Documents;

namespace WinCC
{
    /// <summary>
    /// Главное окно: кнопки, вкладки файлов, нижняя панель с выводом компилятора и ошибками, строка состояния.
    /// Работа с файлами — MainWindow.Files.cs, сборка и запуск — MainWindow.Build.cs, проект и панель сбоку — MainWindow.Project.cs.
    /// </summary>
    public partial class MainWindow : ThemedWindow
    {
        readonly Settings settings;
        /// <summary>Окно для снимка: ничего не запоминает.</summary>
        readonly bool snapshotMode;

        public MainWindow() : this(false) { }

        public MainWindow(bool snapshot)
        {
            InitializeComponent();
            snapshotMode = snapshot;
            settings = snapshot ? new Settings() : Settings.Load();

            foreach (ProgramKind k in ProgramKinds.All)
                KindBox.Items.Add(new ComboBoxItem { Content = ProgramKinds.Title(k), Tag = k });
            KindBox.SelectedIndex = Array.IndexOf(ProgramKinds.All, settings.Kind);
            SettingsButton.Click += (s, e) => EditSettings();
            Editor.CodeEditor.CompletionAfterLetters = settings.HintLetters;
            // подсказки ввода берут имена и из других открытых файлов
            Editor.CodeEditor.OpenTexts = () => System.Linq.Enumerable.Select(Documents,
                d => new System.Collections.Generic.KeyValuePair<string, string>(d.Name, d.Editor.Text));
            KindBox.SelectionChanged += (s, e) => OnKindChosen();
            BottomRow.Height = new GridLength(settings.BottomShare, GridUnitType.Star);

            NewButton.Click += (s, e) => NewFileByKind();
            HintNewButton.Click += (s, e) => NewFileByKind();
            OpenButton.Click += (s, e) => OpenFiles();
            HintOpenButton.Click += (s, e) => OpenFiles();
            SaveButton.Click += (s, e) => SaveAll();
            BuildButton.Click += (s, e) => StartBuild(false);
            RunButton.Click += (s, e) => StartBuild(true);
            HelpButton.Click += (s, e) => OpenManual();
            ApiGenButton.Click += (s, e) => GenerateApiDefs();

            Docs.SelectionChanged += (s, e) => { if (e.Source == Docs) OnActiveChanged(); };
            ErrorList.PreviewMouseLeftButtonUp += ErrorList_Click;
            ErrorList.KeyDown += (s, e) => { if (e.Key == Key.Enter) GoToMessage(ErrorList.SelectedItem as CompilerMessage); };
            OutputBox.MouseDoubleClick += OutputBox_DoubleClick;
            PreviewKeyDown += OnWindowKeyDown;
            DragOver += OnDragOver;
            Drop += OnDrop;
            Activated += (s, e) => UpdateCompilerState();

            InitProjectPanel();
            InitDebug();
            UpdateCompilerState();
            UpdateErrors();
            UpdateEmptyState();
            UpdateStatus();
        }

        ProgramKind CurrentKind
        {
            get
            {
                var item = KindBox.SelectedItem as ComboBoxItem;
                return item != null ? (ProgramKind)item.Tag : ProgramKind.Console;
            }
        }

        SourceDocument Current
        {
            get
            {
                var tab = Docs.SelectedItem as TabItem;
                return tab != null ? tab.Tag as SourceDocument : null;
            }
        }

        System.Collections.Generic.IEnumerable<SourceDocument> Documents
        {
            get { return Docs.Items.OfType<TabItem>().Select(t => t.Tag as SourceDocument).Where(d => d != null); }
        }

        /// <summary>Открыть проект и файлы прошлого раза; если файлов нет — один новый файл с заготовкой.</summary>
        public void RestoreSession()
        {
            foreach (string f in settings.Files)
                if (File.Exists(f)) OpenPath(f, false);
            if (settings.Active >= 0 && settings.Active < Docs.Items.Count) Docs.SelectedIndex = settings.Active;
            if (settings.Project != null && File.Exists(settings.Project)) OpenProject(settings.Project, Docs.Items.Count == 0);
            if (Docs.Items.Count == 0) NewFileByKind();
        }

        void OnActiveChanged()
        {
            UpdateStatus();
            var doc = Current;
            if (doc != null) Dispatcher.BeginInvoke(new Action(() => doc.Editor.FocusEditor()), System.Windows.Threading.DispatcherPriority.Input);
        }

        void UpdateEmptyState()
        {
            bool empty = Docs.Items.Count == 0;
            EmptyHint.Visibility = empty ? Visibility.Visible : Visibility.Collapsed;
            Docs.Visibility = empty ? Visibility.Hidden : Visibility.Visible;
            bool buildable = (!empty || project != null) && !building && !Debugging;
            SaveButton.IsEnabled = (!empty || project != null) && !building;
            BuildButton.IsEnabled = buildable;
            RunButton.IsEnabled = buildable;
            if (!Debugging) DebugButton.IsEnabled = buildable;
        }

        void UpdateStatus()
        {
            var doc = Current;
            PathStatus.Text = doc != null ? doc.Path ?? Loc.T("UnsavedPath")
                            : project != null ? project.Path : "";
            CaretStatus.Text = doc == null ? "" : Loc.F("Caret", doc.Editor.CaretRow, doc.Editor.CaretColumn);
            EncodingStatus.Text = doc == null ? "" : doc.EncodingName;
            KindStatus.Text = (project != null ? Loc.F("StatusProject", project.Name) : "") + Loc.F("StatusConfig", BuildConfigs.Title(CurrentConfig))
                              + Loc.F("StatusKind", ProgramKinds.Title(CurrentKind));
            ProjectSide.SetActiveFile(doc != null ? doc.Path : null);
        }

        void UpdateCompilerState()
        {
            bool found = Compiler.Exists;
            CompilerIcon.Kind = found ? IconKind.Success : IconKind.Warning;
            CompilerIcon.SetResourceReference(ThemeLibrary.Icon.ForegroundProperty, found ? "Theme.Success" : "Theme.Warning");
            CompilerText.Text = found ? Loc.T("WccFound") : Loc.T("WccMissing");
            CompilerText.ToolTip = Compiler.WccPath;
            CompilerIcon.ToolTip = Compiler.WccPath;
        }

        /// <summary>Окно настроек; новый язык сразу применяется ко всему окну.</summary>
        void EditSettings()
        {
            var dlg = new SettingsDialog(this, settings.Language, settings.HintLetters);
            if (dlg.ShowDialog() != true) return;
            bool newLanguage = dlg.Language != settings.Language;
            settings.Language = dlg.Language;
            settings.HintLetters = dlg.HintLetters;
            Editor.CodeEditor.CompletionAfterLetters = dlg.HintLetters;
            if (!snapshotMode) settings.Save();
            if (newLanguage) ApplyLanguage();
        }

        /// <summary>Применить язык окна: надписи XAML меняются сами, надписи, сделанные кодом, обновляются здесь.</summary>
        void ApplyLanguage()
        {
            Loc.Apply(settings.Language);
            foreach (ComboBoxItem item in KindBox.Items) item.Content = ProgramKinds.Title((ProgramKind)item.Tag);
            foreach (ComboBoxItem item in ConfigBox.Items) item.Content = BuildConfigs.Title((BuildConfig)item.Tag);
            UpdateDebugUi();
            foreach (var doc in Documents) doc.RefreshTexts();
            ProjectSide.Refresh();
            UpdateCompilerState();
            UpdateErrors();
            UpdateStatus();
        }

        void OnWindowKeyDown(object sender, KeyEventArgs e)
        {
            var mods = Keyboard.Modifiers;
            Key key = e.Key == Key.System ? e.SystemKey : e.Key;
            bool handled = true;
            if (DebugKey(mods, key)) { }
            else if (mods == ModifierKeys.Control && key == Key.N) NewFileByKind();
            else if (mods == ModifierKeys.Control && key == Key.O) OpenFiles();
            else if (mods == ModifierKeys.Control && key == Key.S) SaveAll();
            else if (mods == (ModifierKeys.Control | ModifierKeys.Shift) && key == Key.S) SaveCurrent(true);
            else if (mods == ModifierKeys.Control && (key == Key.W || key == Key.F4)) { if (Current != null) CloseDocument(Current); }
            else if (mods == ModifierKeys.None && key == Key.F7) StartBuild(false);
            else if (mods == ModifierKeys.Control && key == Key.B) StartBuild(false);
            else if (mods == ModifierKeys.None && key == Key.F1) OpenManual();
            else if (mods == (ModifierKeys.Control | ModifierKeys.Shift) && key == Key.E) ShowProjectPanel(!ProjectPanelShown);
            else handled = false;
            if (handled) e.Handled = true;
        }

        void OnDragOver(object sender, DragEventArgs e)
        {
            e.Effects = e.Data.GetDataPresent(DataFormats.FileDrop) ? DragDropEffects.Copy : DragDropEffects.None;
            e.Handled = true;
        }

        void OnDrop(object sender, DragEventArgs e)
        {
            var files = e.Data.GetData(DataFormats.FileDrop) as string[];
            if (files == null) return;
            foreach (string f in files)
                if (File.Exists(f)) OpenPath(f, true);
        }

        protected override void OnClosing(CancelEventArgs e)
        {
            base.OnClosing(e);
            if (e.Cancel) return;
            foreach (var doc in Documents.ToList())
            {
                if (!doc.IsModified) continue;
                Docs.SelectedItem = doc.Tab;
                if (!ConfirmDiscard(doc)) { e.Cancel = true; return; }
            }
            compiler.Cancel();
            if (engine != null) engine.Command(DebugCommand.Stop);
            if (snapshotMode) return;
            SaveBreakpoints();
            settings.Files.Clear();
            foreach (var doc in Documents)
                if (!doc.IsUntitled) settings.Files.Add(doc.Path);
            settings.Active = Docs.SelectedIndex;
            if (project == null) { settings.Kind = CurrentKind; settings.Config = CurrentConfig; }
            settings.Project = project != null ? project.Path : null;
            if (ProjectPanelShown && ProjectColumn.ActualWidth > 0) settings.PanelWidth = ProjectColumn.ActualWidth;
            if (BottomRow.ActualHeight > 0 && EditorRow.ActualHeight > 0)
                settings.BottomShare = BottomRow.ActualHeight / EditorRow.ActualHeight;
            settings.Save();
        }
    }
}
