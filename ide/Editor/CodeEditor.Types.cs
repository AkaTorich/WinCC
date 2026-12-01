using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows.Threading;
using WinCC.Editor.Completion;

namespace WinCC.Editor
{
    /// <summary>
    /// Типы для подсветки, как в Visual Studio: всё, что объявлено типом (typedef, #define с именем типа)
    /// в подключённых заголовках и в самом файле — SOCKET, SIZE_T, HCRYPTPROV, свои структуры. Берутся из тех же
    /// разобранных заголовков, что и подсказки ввода; пересчитываются через полсекунды после правки.
    /// </summary>
    public partial class CodeEditor
    {
        HashSet<string> knownTypes = new HashSet<string>(StringComparer.Ordinal);
        DispatcherTimer typesTimer;

        /// <summary>Типы из заголовков и файла, кроме встроенных в CLexer.</summary>
        internal ICollection<string> KnownTypes { get { return knownTypes; } }

        void InitTypes()
        {
            typesTimer = new DispatcherTimer(DispatcherPriority.Background) { Interval = TimeSpan.FromMilliseconds(500) };
            typesTimer.Tick += (s, e) => { typesTimer.Stop(); UpdateKnownTypes(); };
            Box.TextChanged += (s, e) => ScheduleTypes();
            Loaded += (s, e) => ScheduleTypes();
        }

        void ScheduleTypes()
        {
            if (typesTimer == null) return;
            typesTimer.Stop();
            typesTimer.Start();
        }

        void UpdateKnownTypes()
        {
            HashSet<string> found;
            try
            {
                found = new HashSet<string>(
                    Declarations.Parse(text, "").Concat(HeaderIndex.For(text, FileFolder))
                        .Where(s => s.Kind == SymbolKind.Type && !string.IsNullOrEmpty(s.Name))
                        .Select(s => s.Name),
                    StringComparer.Ordinal);
            }
            catch (Exception) { return; }      // недописанный текст: оставить, что было
            if (found.SetEquals(knownTypes)) return;
            knownTypes = found;
            Redraw();
        }
    }
}
