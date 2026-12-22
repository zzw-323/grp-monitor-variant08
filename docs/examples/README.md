# Примеры результатов запуска

Файлы получены командой:

```powershell
.\build\Release\grp-monitor.exe --config config\grp.conf --profile mixed --cycles 24 `
    --log docs\examples\grp.log --report docs\examples\grp_report.txt --quiet
```

- `grp.log` — журнал измерений и событий (49 записей для сценария mixed);
- `grp_report.txt` — отчёт с производственными показателями, статистикой и
  хронологией событий.

Дата и время формирования отчёта фиксируются при запуске.
