"""Пакет общих модулей скриптов проекта.

Здесь лежат переиспользуемые части скриптов `scripts/`: реестр и запуск
стандартных архиваторов (`general_stdarch`), вызов компрессора PUSHK
(`general_pushk`), RLE-разбиение (`general_rle`), построение отчётов
(`general_markdown`, `general_report`), работа с путями и свойствами
(`general_paths`, `general_props`), пакетная обработка (`general_batch`),
CLI-утилиты (`general_cli`) и сводная статистика (`general_stat`).

Импорт из скриптов `scripts/` (каталог `scripts` находится в `sys.path`
при запуске `python3 scripts/<script>.py`):

    from general.general_stdarch import TOOL_SPECS
    from general.general_pushk import run_pushk
    from general.general_stat import StatSpec, run_stat_cli

Модули, у которых есть CLI (`general_pushk`, `general_rle`,
`general_stdarch`), запускаются напрямую и не импортируют другие модули
пакета:

    python3 scripts/general/general_pushk.py --help
"""
