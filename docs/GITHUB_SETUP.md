# Публикация проекта на GitHub

> **Текущий статус.** Репозиторий уже создан и опубликован:
> https://github.com/zzw-323/grp-monitor-variant08. Страница документации:
> https://zzw-323.github.io/grp-monitor-variant08/. Ниже оставлена
> воспроизводимая инструкция для переноса/повторной настройки.

В репозитории уже подготовлены:

| Файл | Назначение |
|---|---|
| `.github/workflows/ci.yml` | сборка и тесты на Linux/GCC и Windows/MSVC |
| `.github/workflows/docs.yml` | сборка Doxygen и публикация на GitHub Pages |
| `.github/workflows/release.yml` | release-архивы и GitHub Release по тегу `v*` |
| `.github/dependabot.yml` | еженедельные PR-обновления GitHub Actions |
| `.github/ISSUE_TEMPLATE/` | формы сообщения об ошибке и предложения |
| `.github/pull_request_template.md` | шаблон pull request |
| `docs/Doxyfile` | конфигурация Doxygen для Pages |
| `CODE_OF_CONDUCT.md`, `CONTRIBUTING.md`, `SECURITY.md` | правила участия |

Локальный Git-репозиторий уже содержит ветки `main` и `develop`, а также тег
`v1.1.0`. Ниже — действия, которые нужно выполнить в вашем аккаунте GitHub.
**Настройте Actions и Pages до первого push**, чтобы workflow публикации
документации не завершился ошибкой.

## 1. Создать удалённый репозиторий

Рекомендуемое имя: `grp-monitor`.

### Вариант A — через сайт GitHub

1. Создайте **пустой** публичный репозиторий `grp-monitor`.
2. **Не** добавляйте README, `.gitignore` и лицензию: они уже есть в локальном
   репозитории и создадут лишний конфликт при первом push.

### Вариант B — через GitHub CLI

```sh
gh auth login
gh repo create OWNER/REPO --public --source=. --remote=origin
```

Команда создаёт репозиторий и добавляет remote, но пока ничего не отправляет.
Замените `OWNER` на ваш GitHub-логин, `REPO` — на имя репозитория.

## 2. Настроить Actions и Pages до первого push

### Actions

1. **Settings → Actions → General → Actions permissions** — разрешите
   использование Actions.
2. **Workflow permissions** — выберите **Read and write permissions**. Это нужно
   workflow `Release`, который создаёт GitHub Release и загружает туда архивы.
   В самих workflow права ограничены: `contents: write` получает только job
   публикации релиза.
3. Не создавайте дополнительные секреты: используется стандартный `GITHUB_TOKEN`.

### Pages

1. **Settings → Pages → Build and deployment → Source** → **GitHub Actions**.
2. Адрес будущей страницы:
   `https://OWNER.github.io/REPO/`.

Дополнительно в **Settings → Code security** рекомендуется включить Dependabot
alerts и security updates, а в **Settings → Security** — Private vulnerability
reporting (для [SECURITY.md](../SECURITY.md)).

## 3. Добавить remote и выполнить первый push

Если использовался вариант A:

```sh
git remote add origin https://github.com/OWNER/REPO.git
```

Для SSH:

```sh
git remote add origin git@github.com:OWNER/REPO.git
```

Проверьте remote и отправьте ветки и тег:

```sh
git remote -v
git push -u origin main
git push -u origin develop
git push origin v1.1.0
```

## 4. Проверить первый CI и Pages

После push должны запуститься:

| Workflow | Результат |
|---|---|
| `CMake CI` | два задания: `Linux / GCC` и `Windows / MSVC` |
| `Documentation` | сборка Doxygen и публикация Pages |
| `Release` | только при push тега `v*` |

Workflow `Documentation` запускает `doxygen docs/Doxyfile` и загружает
`docs/doxygen/html` как artifact Pages. Локально сгенерированные HTML-файлы в
репозиторий не коммитятся и перечислены в `.gitignore`.

Проверьте:

```sh
git ls-remote --tags origin
```

и страницу **Actions** в репозитории. Локальная проверка проекта:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Если Pages не были включены, шаг `Configure GitHub Pages` завершится ошибкой
`Get Pages site failed`. Включите Pages и перезапустите workflow.

## 5. Настроить защиту веток

В **Settings → Branches → Branch protection rules** создайте правила для `main`
и `develop`:

- Require a pull request before merging;
- Require status checks to pass before merging;
- выберите проверки `Linux / GCC` и `Windows / MSVC`;
- Require branches to be up to date before merging (по возможности);
- запрет force-push для `main`/`develop`.

Порядок работы: `feature/*` → pull request в `develop`, затем `develop` → pull
request в `main`. Подробнее — в [GIT_WORKFLOW.md](GIT_WORKFLOW.md).

## 6. Создать релиз

Тег `v1.1.0` уже указывает на текущую версию. Его push запускает workflow
`Release`:

```sh
git push origin v1.1.0
```

Workflow создаёт:

- `grp-monitor-v1.1.0-windows-x64.zip`;
- `grp-monitor-v1.1.0-linux-x86_64.tar.gz`;
- `SHA256SUMS.txt`;
- GitHub Release с автоматически сформированными заметками.

В архивах: исполняемый файл, `README.md`, `LICENSE`, `CHANGELOG.md`,
`CONTRIBUTING.md`, `CODE_OF_CONDUCT.md`, `SECURITY.md`, конфигурация, пример
данных и каталог `docs`.

Для следующей версии:

```sh
git tag -a v1.0.1 -m "GRP Monitor 1.0.1"
git push origin v1.0.1
```

Перед релизом обновите версию в `CMakeLists.txt`, `docs/Doxyfile` и
`CHANGELOG.md`.

## 7. Описание репозитория и бейджи

Заполните **About**:

- **Description:** «C++17 console application for gas distribution station monitoring:
  configuration, PRNG/CSV sources, alarms, logging, reports, UML, CMake, GoogleTest,
  Doxygen».
- **Website:** `https://OWNER.github.io/REPO/`.
- **Topics:** `cpp17`, `cmake`, `googletest`, `doxygen`, `uml`, `design-patterns`,
  `gas-monitoring`, `console-application`.

Через GitHub CLI:

```sh
gh repo edit OWNER/REPO \
  --description "C++17 console application for gas distribution station monitoring" \
  --homepage "https://OWNER.github.io/REPO/" \
  --add-topic cpp17 --add-topic cmake --add-topic googletest \
  --add-topic doxygen --add-topic uml --add-topic design-patterns
```

Динамические бейджи CI, Documentation и Release уже добавлены в `README.md`.
При переносе проекта в другой репозиторий замените в их URL
`zzw-323/grp-monitor-variant08` на `OWNER/REPO`.

## 8. Заполнить реквизиты в отчёте

Реквизиты репозитория и GitHub Pages уже указаны в `docs/REPORT_RU.md` и `docs/REPORT.md`,
раздел 10.1. Титульные листы заполнены: Чжан Цзывэнь и zhouyuan-918, группа P-367,
преподаватель Канашев Евгений Александрович, вклад участников — по 50 %. При
изменении состава команды обновите оба файла отчёта.

После изменения документации workflow `Documentation` пересоберёт Pages.

## 9. Проверка перед защитой

- [ ] `git remote -v` показывает ваш репозиторий;
- [ ] `main`, `develop` и `v1.1.0` отправлены;
- [ ] зелёные проверки `Linux / GCC` и `Windows / MSVC`;
- [ ] GitHub Pages открывается и содержит отчёт и UML-диаграммы;
- [ ] GitHub Release `v1.1.0` содержит два архива и `SHA256SUMS.txt`;
- [ ] бейджи и ссылки в README указывают на актуальный репозиторий;
- [ ] в отчёте указаны URL репозитория/Pages и заполнены ФИО и группа;
- [ ] настроена защита `main` и `develop`;
- [ ] создан хотя бы один pull request по шаблону и получено ревью.

## 10. Безопасность и обслуживание

- Не добавляйте в репозиторий токены, пароли и приватные ключи.
- О проблемах безопасности сообщайте по правилам [SECURITY.md](../SECURITY.md), а
  не через публичный issue.
- Dependabot будет еженедельно открывать сгруппированные PR с обновлениями
  GitHub Actions.
- При обновлении GoogleTest обновите каталог `third_party/googletest` и проверьте
  прохождение `ctest`.
