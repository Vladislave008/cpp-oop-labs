"""Build the lab 6 report with ReportLab; listings are read from project sources."""

from __future__ import annotations

import re
from html import escape
from pathlib import Path

from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER, TA_JUSTIFY, TA_LEFT
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (
    BaseDocTemplate, Flowable, Frame, KeepTogether, NextPageTemplate,
    PageBreak, PageTemplate, Paragraph, Spacer, Table, TableStyle,
)
from reportlab.platypus.tableofcontents import TableOfContents


HERE = Path(__file__).resolve().parent
LAB = HERE.parent.parent
OUTPUT = HERE / "report.pdf"
FONT_DIR = Path("C:/Windows/Fonts")
PAGE_W, PAGE_H = A4
LEFT, RIGHT, TOP, BOTTOM = 30 * mm, 15 * mm, 20 * mm, 20 * mm
WIDTH = PAGE_W - LEFT - RIGHT

for name, filename in [
    ("Times", "times.ttf"), ("Times-Bold", "timesbd.ttf"),
    ("Times-Italic", "timesi.ttf"), ("Times-BoldItalic", "timesbi.ttf"),
    ("Consolas", "consola.ttf"), ("Consolas-Bold", "consolab.ttf"),
]:
    pdfmetrics.registerFont(TTFont(name, str(FONT_DIR / filename)))
pdfmetrics.registerFontFamily(
    "Times", normal="Times", bold="Times-Bold", italic="Times-Italic",
    boldItalic="Times-BoldItalic",
)

BODY = ParagraphStyle(
    "Body", fontName="Times", fontSize=12, leading=14.5,
    alignment=TA_JUSTIFY, firstLineIndent=12.5 * mm, spaceAfter=4,
    allowWidows=0, allowOrphans=0,
)
H1 = ParagraphStyle(
    "Heading1", parent=BODY, fontName="Times-Bold", fontSize=16,
    leading=19, alignment=TA_LEFT, firstLineIndent=0,
    spaceBefore=14, spaceAfter=10, keepWithNext=True,
)
H2 = ParagraphStyle(
    "Heading2", parent=H1, fontSize=13.5, leading=16,
    spaceBefore=11, spaceAfter=7,
)
CELL = ParagraphStyle(
    "Cell", parent=BODY, fontSize=10, leading=12,
    firstLineIndent=0, alignment=TA_LEFT, spaceAfter=0,
)
CAPTION = ParagraphStyle(
    "Caption", parent=CELL, fontName="Times-Italic", spaceBefore=5,
    spaceAfter=6, keepWithNext=True,
)


def markup(text: str) -> str:
    chunks = re.split(r"(`[^`]+`)", text)
    return "".join(
        '<font name="Consolas" size="9.5">' + escape(chunk[1:-1]) + "</font>"
        if chunk.startswith("`") else escape(chunk)
        for chunk in chunks
    )


def p(text: str, style=BODY) -> Paragraph:
    return Paragraph(markup(text), style)


class CodeBlock(Flowable):
    """Numbered, width-aware code listing that can split between source lines."""

    font_size = 8.3
    leading = 10.5
    inset = 29

    def __init__(self, text="", first_line=1, rows=None):
        super().__init__()
        self.source = text
        self.first_line = first_line
        self.rows = rows
        self.spaceBefore = 3
        self.spaceAfter = 9

    def wrap(self, avail_width, avail_height):
        self.width = avail_width
        if self.rows is None:
            self.rows = []
            limit = avail_width - self.inset - 7
            for number, original in enumerate(self.source.expandtabs(4).splitlines(), self.first_line):
                line = original.rstrip()
                first = True
                while pdfmetrics.stringWidth(line, "Consolas", self.font_size) > limit:
                    cut = min(len(line), int(limit / (self.font_size * 0.55)))
                    while pdfmetrics.stringWidth(line[:cut], "Consolas", self.font_size) > limit:
                        cut -= 1
                    space = line.rfind(" ", 0, cut + 1)
                    if space > max(8, cut // 2):
                        cut = space
                    self.rows.append((str(number) if first else "", line[:cut]))
                    line = "    " + line[cut:].lstrip()
                    first = False
                self.rows.append((str(number) if first else "", line))
        self.height = len(self.rows) * self.leading + 9
        return self.width, self.height

    def split(self, avail_width, avail_height):
        self.wrap(avail_width, avail_height)
        fit = int((avail_height - 9) // self.leading)
        if fit < 3:
            return []
        if fit >= len(self.rows):
            return [self]
        if len(self.rows) - fit < 3:
            fit -= 3 - (len(self.rows) - fit)
        return [CodeBlock(rows=self.rows[:fit]), CodeBlock(rows=self.rows[fit:])]

    def draw(self):
        canvas = self.canv
        canvas.setStrokeColor(colors.HexColor("#777777"))
        canvas.setLineWidth(0.6)
        canvas.line(20, 0, 20, self.height)
        for index, (number, line) in enumerate(self.rows):
            y = self.height - 10 - index * self.leading
            canvas.setFillColor(colors.HexColor("#888888"))
            canvas.setFont("Consolas", 6.4)
            canvas.drawRightString(14, y, number)
            canvas.setFillColor(colors.black)
            canvas.setFont("Consolas", self.font_size)
            canvas.drawString(self.inset, y, line)


def excerpt(relative: str, start: str, end: str | None = None):
    source = (LAB / relative).read_text(encoding="utf-8")
    position = source.index(start)
    if end is None:
        opening = source.index("{", position)
        depth = 1
        cursor = opening + 1
        while depth:
            depth += (source[cursor] == "{") - (source[cursor] == "}")
            cursor += 1
        finish = cursor + (source[cursor:cursor + 1] == ";")
    else:
        finish = source.index(end, position)
    return CodeBlock(source[position:finish].rstrip(), source[:position].count("\n") + 1)


def table(headers, rows, widths):
    content = [[p(value, CELL) for value in headers]]
    content += [[p(value, CELL) for value in row] for row in rows]
    result = Table(content, colWidths=widths, repeatRows=1, hAlign="LEFT")
    result.setStyle(TableStyle([
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("LINEABOVE", (0, 0), (-1, 0), 0.8, colors.black),
        ("LINEBELOW", (0, 0), (-1, 0), 0.5, colors.black),
        ("LINEBELOW", (0, -1), (-1, -1), 0.8, colors.black),
        ("TOPPADDING", (0, 0), (-1, -1), 4),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
        ("LEFTPADDING", (0, 0), (-1, -1), 4),
        ("RIGHTPADDING", (0, 0), (-1, -1), 6),
    ]))
    result.spaceAfter = 8
    return result


def title_page(canvas, doc):
    def centered(text, y, size=14, bold=False):
        canvas.setFont("Times-Bold" if bold else "Times", size)
        canvas.drawCentredString(LEFT + WIDTH / 2, y * mm, text)

    centered("Московский авиационный институт", 273, 18)
    centered("(национальный исследовательский университет)", 266, 14)
    centered("Кафедра 806 «Вычислительная математика и программирование»", 253, 14)
    centered("01.03.02 «Прикладная математика и информатика»", 243, 14)
    centered("Объектно-ориентированное программирование (семестр 1)", 233, 14)
    centered("ЛАБОРАТОРНАЯ РАБОТА 6", 167, 23, True)
    centered("КОНТЕЙНЕРЫ STL И ПРИНЦИПЫ SOLID", 154, 16, True)
    centered("ЭЛЕКТРОННАЯ БИБЛИОТЕКА", 144, 16, True)
    centered("Вариант 5", 124, 14)
    canvas.setFont("Times", 12)
    x = LEFT + WIDTH * 0.45
    canvas.drawString(x, 59 * mm, "Выполнил: Яшнов В.А.")
    canvas.drawString(x, 49 * mm, "Группа: М8О-203БВ-25")
    canvas.drawString(x, 39 * mm, "Преподаватель: Дзюба Д.В.")
    centered("Москва, 2026", 23, 14)


def normal_page(canvas, doc):
    canvas.saveState()
    canvas.setFont("Times", 9.5)
    canvas.drawString(LEFT, PAGE_H - 10 * mm, "МАИ · кафедра 806 · ООП")
    canvas.drawRightString(PAGE_W - RIGHT, PAGE_H - 10 * mm,
                          "Лабораторная работа 6 · вариант 5")
    canvas.setLineWidth(0.4)
    canvas.line(LEFT, PAGE_H - 12 * mm, PAGE_W - RIGHT, PAGE_H - 12 * mm)
    if doc.page > 2:
        canvas.setFont("Times", 11)
        canvas.drawCentredString(PAGE_W / 2, 11 * mm, str(doc.page - 1))
    canvas.restoreState()


class ReportDoc(BaseDocTemplate):
    def afterFlowable(self, flowable):
        if isinstance(flowable, Paragraph) and flowable.style.name in {"Heading1", "Heading2"}:
            level = 0 if flowable.style.name == "Heading1" else 1
            text = flowable.getPlainText()
            key = "heading-" + re.sub(r"[^0-9]", "", text.split(" ", 1)[0])
            self.canv.bookmarkPage(key)
            self.canv.addOutlineEntry(text, key, level=level)
            self.notify("TOCEntry", (level, text, self.page - 1, key))


def build():
    doc = ReportDoc(
        str(OUTPUT), pagesize=A4, leftMargin=LEFT, rightMargin=RIGHT,
        topMargin=TOP, bottomMargin=BOTTOM,
        title="Лабораторная работа 6. Электронная библиотека. Вариант 5",
        author="Яшнов В.А.", subject="STL, SOLID, CQRS, C++20",
    )
    frame = Frame(LEFT, BOTTOM, WIDTH, PAGE_H - TOP - BOTTOM,
                  leftPadding=0, rightPadding=0, topPadding=0, bottomPadding=0)
    doc.addPageTemplates([
        PageTemplate(id="Title", frames=[frame], onPage=title_page),
        PageTemplate(id="Normal", frames=[frame], onPage=normal_page),
    ])
    story = [Spacer(1, 1), NextPageTemplate("Normal"), PageBreak()]
    story.append(p("Содержание", ParagraphStyle("TocTitle", parent=H1)))
    toc = TableOfContents()
    toc.levelStyles = [
        ParagraphStyle("Toc1", fontName="Times", fontSize=12, leading=16,
                       leftIndent=0, firstLineIndent=0, spaceBefore=5),
        ParagraphStyle("Toc2", fontName="Times", fontSize=11, leading=14,
                       leftIndent=16, firstLineIndent=0, spaceBefore=1),
    ]
    story.extend([toc, PageBreak()])

    def h1(text): story.append(p(text, H1))
    def h2(text): story.append(p(text, H2))
    def body(text): story.append(p(text))
    def listing(caption, block):
        story.extend([p(caption, CAPTION), block])

    h1("1 Условие задачи")
    h2("1.1 Цель и требования")
    body("Получить практические навыки применения принципов SOLID и стандартной библиотеки STL. "
         "Разработать консольную программу на C++20, в которой данные хранятся в трёх таблицах в памяти. "
         "Использовать стандартные контейнеры и алгоритмы, разделить обязанности классов и обеспечить "
         "расширение видов основной сущности и критериев поиска без изменения существующих классов и меню. "
         "Допускается одна строка регистрации нового вида или критерия.")
    body("Обязательные операции: создание, поиск, изменение и удаление записи; отбор и подсчёт записей "
         "по условию; вычисление суммы или среднего; вывод топ-N и удаление записей по условию. "
         "Нужны консольное меню, не менее 12 тестов Google Test и сборка с флагами "
         "`-Wall -Wextra -Wpedantic` без предупреждений. В работе реализовано 15 тестов.")
    h2("1.2 Вариант 5")
    body("Предметная область - электронная библиотека. Таблицы: книги, пользователи и подписки. "
         "Основная полиморфная сущность - подписка: бесплатная и премиум. Признаки поиска книг - "
         "рейтинг и жанр. Конкретные поля, правила доступа и связи выбраны при проектировании.")

    h1("2 Описание программы")
    h2("2.1 Структура классов")
    story.append(table(["Класс", "Назначение"], [
        ("`Book`, `User`", "Обычные записи книги и пользователя без общего родителя."),
        ("`Subscription`", "Абстрактная подписка: ID, ID владельца, вид, цена, лимит и проверка доступа."),
        ("`FreeSubscription`, `PremiumSubscription`", "Конкретные тарифы с разными ограничениями доступа."),
        ("`IRepository<T>`, `MapRepository<T>`", "Контракт CRUD и таблица на `std::map` с владением записями через `unique_ptr`."),
        ("`BookCriterion`", "Абстрактная проверка книги методом `matches`."),
        ("`GenreCriterion`, `RatingCriterion`", "Совпадение жанра и минимальный рейтинг включительно."),
        ("`FactoryRegistry`", "Реестр фабрик, названий и подсказок для меню."),
        ("`LibraryCommands`", "Изменение данных, валидация и проверка связей."),
        ("`LibraryQueries`", "Чтение, выборки, подсчёт, среднее, топ-N и проверка доступа."),
        ("`Library`", "Владеет тремя таблицами и реестрами, связывает сервисы."),
    ], [WIDTH * 0.35, WIDTH * 0.65]))
    body("Исходники находятся в каталоге `src`, тесты - в `tests`, условие и отчёт - в `docs`. "
         "CMake создаёт библиотеку `electronic_library`, консольное приложение `lab_6` и программу "
         "`test_library`. Сервисы не используют `cin` и `cout`: ввод и вывод сосредоточены в `main.cpp`.")

    h2("2.2 Данные и целостность связей")
    body("Книга содержит положительный ID, название, автора, жанр, рейтинг от 0 до 5 и признак "
         "премиум-доступа. Пользователь содержит положительный ID, имя и email. Строковые поля не "
         "могут быть пустыми или состоять только из пробельных символов; формат email отдельно не "
         "проверяется. Значения рейтинга NaN и бесконечность отклоняются.")
    body("Подписка хранится отдельно от пользователя и содержит его ID. У пользователя может быть "
         "не более одной подписки. Перед оформлением или изменением подписки проверяются существование "
         "владельца и отсутствие другой подписки у него. Изменение позволяет сменить тариф или владельца "
         "с сохранением ID подписки. При удалении пользователя его подписка удаляется автоматически; "
         "удаление книги не затрагивает остальные таблицы.")
    story.append(table(["Тариф", "Цена в месяц", "Лимит книг", "Доступ к каталогу"], [
        ("Бесплатный", "0 руб.", "3", "Только обычные книги"),
        ("Премиум", "499 руб.", "100", "Все книги"),
    ], [WIDTH * .22, WIDTH * .2, WIDTH * .19, WIDTH * .39]))
    body("Цена и лимит заданы именованными константами `static constexpr` в классах тарифов. "
         "Различие поведения выражено методом `can_access`: бесплатная подписка отклоняет книги "
         "с признаком `premium_only`, премиум разрешает доступ к любой книге. Пользователь без подписки "
         "доступа не имеет; он может оформить бесплатную подписку.")
    body("Лимит описывает тариф, но выдачи и количество прочитанных книг не учитываются: таблицы выдач "
         "в данном варианте нет. Данные существуют до завершения программы; сохранение в файл "
         "или внешняя база данных не используются.")

    h2("2.3 Хранение, владение и ошибки")
    body("Каждая таблица реализована экземпляром `MapRepository<T>`. Контейнер "
         "`std::map<int, std::unique_ptr<T>>` сопоставляет ID единственного владельца записи. "
         "Для подписок указатель на базовый класс сохраняет полиморфизм; виртуальный деструктор "
         "обеспечивает корректное уничтожение наследников. Общий шаблон избавляет от трёх "
         "копий одинаковых CRUD-операций.")
    body("Запросы списков и выборок возвращают независимые копии, поэтому их можно читать после "
         "удаления или изменения исходных записей. Поиск по ID и поиск подписки владельца возвращают "
         "указатели на константные объекты. Они действительны до замены или удаления соответствующей "
         "записи либо уничтожения библиотеки. Копирование и перемещение `Library` запрещены, "
         "так как сервисы ссылаются на принадлежащие ей хранилища.")
    body("Повторный ID и неверные данные вызывают `std::invalid_argument`, обновление отсутствующей "
         "записи - `std::out_of_range`. Неуспешный поиск возвращает `nullptr`, удаление - `false`. "
         "Проверки выполняются до замены существующей записи. Меню перехватывает исключения, "
         "показывает сообщение и возвращает пользователя в главное меню; конец ввода завершает работу.")

    h2("2.4 Операции и алгоритмы STL")
    story.append(table(["Операция", "Реализация и границы"], [
        ("Поиск по ID", "`std::map::find`, время O(log n)."),
        ("Выборка и подсчёт", "`std::copy_if` и `std::count_if`, O(n). Жанр сравнивается точно с учётом регистра, рейтинг - `rating >= minimum`."),
        ("Средний рейтинг", "Сумма через `std::accumulate`, O(n). Для пустой таблицы возвращается `std::nullopt`."),
        ("Топ-N", "`std::sort`: рейтинг по убыванию, при равенстве ID по возрастанию. O(n log n). N=0 даёт пустую выборку, N больше размера - все книги."),
        ("Удаление по критерию", "Сначала собираются подходящие ID, затем удаляются записи. O(n + k log n), где k - число удаляемых книг."),
        ("Вспомогательные операции", "`std::transform`, `std::find_if`, `std::any_of`, `std::all_of`, `std::for_each`."),
    ], [WIDTH * .29, WIDTH * .71]))

    h2("2.5 SOLID, CQRS и расширяемость")
    body("Обязанности разделены между записями, хранилищами, критериями, сервисами и меню (SRP). "
         "Сервисы зависят от `IRepository<T>`, а не от конкретного контейнера (DIP). Интерфейсы "
         "хранения, критериев и подписок имеют ограниченный набор операций (ISP); наследники "
         "выполняют общий контракт соответствующего базового класса (LSP).")
    body("Команды изменения данных собраны в `LibraryCommands`, а операции чтения - в "
         "`LibraryQueries` (CQRS). Запросы получают хранилища по константным ссылкам. "
         "Критерий знает только книгу, хранилище не знает меню, а меню не знает конкретные "
         "классы тарифов и критериев. Это уменьшает связанность компонентов.")
    body("Для соблюдения OCP использован реестр фабрик. Фабрика - функция, создающая объект; "
         "`std::function<std::unique_ptr<Base>(Args...)>` хранит такую функцию с заданными "
         "типами аргументов. У подписки это два `int`, у критерия - строка. Запись реестра "
         "содержит название для меню, подсказку и функцию создания. Новый наследник "
         "подключается одной строкой регистрации; меню получает варианты выбора из реестра.")
    body("Два рабочих критерия - по жанру и минимальному рейтингу. В тестах дополнительно "
         "определены критерий по автору и студенческая подписка, чтобы подтвердить "
         "расширение без изменения сервисов и меню. Это демонстрационные расширения теста, "
         "в исходное меню программы они не зарегистрированы.")

    h1("3 Ключевые фрагменты реализации")
    body("Ниже приведены наиболее значимые фрагменты текущих исходников. Номера слева "
         "соответствуют строкам указанных файлов; перенос длинной строки не меняет её номер.")
    h2("3.1 Полиморфные подписки")
    listing("Листинг 1. Интерфейс подписки, src/entities.h.",
            excerpt("src/entities.h", "class Subscription {"))
    listing("Листинг 2. Различие тарифов и доступа, src/entities.cpp.",
            excerpt("src/entities.cpp", "std::string_view FreeSubscription::type()", "void validate(const Book& book)"))
    body("Сервис работает через `Subscription` и не проверяет конкретный тип объекта. "
         "Методы цены, лимита и доступа выбираются виртуальным вызовом. Конструкторы "
         "наследуются через `using Subscription::Subscription`.")

    h2("3.2 Общий интерфейс таблиц")
    listing("Листинг 3. Контракт хранилища, src/repository.h.",
            excerpt("src/repository.h", "template <typename T>\nclass IRepository"))
    body("Конкретный `MapRepository<T>` реализует этот контракт с помощью `std::map`. "
         "Определения шаблонных методов размещены в заголовке: они доступны компилятору "
         "при создании версий для `Book`, `User` и `Subscription`.")

    h2("3.3 Фабрики и регистрация")
    listing("Листинг 4. Создание объекта через реестр, src/registry.h.",
            excerpt("src/registry.h", "    std::unique_ptr<Base> create("))
    listing("Листинг 5. Все исходные виды и критерии регистрируются в одном месте, src/criterion.cpp.",
            excerpt("src/criterion.cpp", "void register_defaults("))
    body("Неизвестный ключ и пустой результат фабрики отклоняются. Выбор фабрики не требует "
         "ветвления по конкретным типам в меню. Для нового поиска по автору достаточно "
         "написать наследника `BookCriterion` и зарегистрировать фабрику с ключом `author`.")

    h2("3.4 Выборки, агрегаты и целостность")
    listing("Листинг 6. Отбор книг стандартным алгоритмом, src/library.cpp.",
            excerpt("src/library.cpp", "std::vector<Book> LibraryQueries::select_books("))
    listing("Листинг 7. Средний рейтинг с обработкой пустой таблицы, src/library.cpp.",
            excerpt("src/library.cpp", "std::optional<double> LibraryQueries::average_rating("))
    listing("Листинг 8. Проверки владельца и единственности подписки, src/library.cpp.",
            excerpt("src/library.cpp", "std::unique_ptr<Subscription> LibraryCommands::make_subscription("))
    body("Во время изменения собственная запись с тем же ID исключается из проверки дубликата. "
         "Фабрика должна вернуть подписку с запрошенными ID, иначе операция отклоняется.")
    listing("Листинг 9. Общий Library связывает хранилища и сервисы, src/library.cpp.",
            excerpt("src/library.cpp", "Library::Library()"))

    h1("4 Тестирование и запуск")
    h2("4.1 Сборка")
    body("Используются CMake 3.20+ и компилятор C++20. Google Test находится через "
         "`find_package`, а при отсутствии загружается версия 1.14.0 через `FetchContent`. "
         "Локальные исходники можно указать параметром `FETCHCONTENT_SOURCE_DIR_GOOGLETEST`. "
         "Для GCC включены `-Wall -Wextra -Wpedantic`, для MSVC - `/W4`.")
    body("Основные команды из каталога `lab_6` в Linux или учебном devcontainer:")
    listing("Листинг 10. Сборка, тесты и варианты запуска.", CodeBlock(
        "cmake -S . -B build\n"
        "cmake --build build -j 4\n"
        "ctest --test-dir build --output-on-failure\n"
        "./build/lab_6\n"
        "./build/lab_6 --empty\n"
        "./build/lab_6 --demo"
    ))
    body("При подготовке отчёта выполнены сборка GCC 14.2.0 с Ninja и запуск CTest. "
         "Сборка завершилась без предупреждений, все 15 тестов прошли. Также выполнен "
         "демонстрационный запуск. Опция `ENABLE_ASAN` позволяет включить AddressSanitizer "
         "в дополнительной сборке для Linux.")

    h2("4.2 Функциональные тесты")
    descriptions = [
        ("CRUD книг", "Создание, поиск, обновление, удаление и независимая копия списка."),
        ("CRUD пользователей", "Изменение данных пользователя сохраняет связь с подпиской."),
        ("Валидация", "Неверные ID, пустые поля, отрицательный и превышенный рейтинг, NaN; данные не меняются."),
        ("Отсутствующие ID", "Пустой поиск, неуспешное удаление, исключение при обновлении и неизвестном участнике доступа."),
        ("Дубликаты ID", "Существующие книги, пользователи и подписки не перезаписываются."),
        ("Поведение тарифов", "Цена, лимит и различия доступа к обычной и премиум-книге."),
        ("Изменение подписки", "Смена тарифа и владельца, удаление, независимость снимка."),
        ("Целостность подписок", "Неизвестный владелец, неверный тип, повторная подписка и конфликт при переносе."),
        ("Удаление пользователя", "Удаляется только его подписка, книги и чужие подписки сохраняются."),
        ("Поиск по жанру", "Точное совпадение с учётом регистра, таблица не меняется."),
        ("Поиск по рейтингу", "Включение границы, крайние значения, некорректная строка и бесконечность."),
        ("Подсчёт и среднее", "Верные агрегаты, пустая библиотека и отсутствие среднего."),
        ("Топ-N", "Порядок при равном рейтинге, N=0, N больше размера, пустая таблица."),
        ("Массовое удаление", "Удаляются только подходящие книги; копия выборки остаётся доступна."),
        ("Расширяемость", "Новый тариф и критерий подключаются регистрацией и работают с прежними сервисами."),
    ]
    story.append(table(["№", "Проверка", "Ожидаемое поведение"],
                       [(str(i), a, b) for i, (a, b) in enumerate(descriptions, 1)],
                       [WIDTH * .06, WIDTH * .27, WIDTH * .67]))
    body("Итог CTest: `100% tests passed out of 15`. Пятнадцатый тест использует "
         "новый тариф `StudentSubscription` и новый `AuthorCriterion`; существующие "
         "классы программы при этом не изменяются.")
    listing("Листинг 11. Проверка расширяемости, tests/test_library.cpp.",
            excerpt("tests/test_library.cpp", "TEST_F(LibraryTest, NewSubscriptionAndCriterionNeedOnlyRegistration)"))

    h2("4.3 Демонстрационный сценарий")
    body("Обычный запуск создаёт четыре книги, двух пользователей и две подписки. "
         "Ключ `--empty` оставляет таблицы пустыми, `--demo` выполняет готовый сценарий "
         "без ввода. Меню содержит CRUD каждой таблицы, отбор, подсчёт, среднее, топ-N, "
         "массовое удаление и проверку доступа. Текст меню английский, ввод построчный, "
         "дробные значения задаются через точку.")
    story.append(table(["Действие --demo", "Результат"], [
        ("Поиск жанра sci-fi", "Dune и The Martian"),
        ("Подсчёт rating >= 4.8", "2 книги"),
        ("Средний рейтинг", "4.65"),
        ("Топ-2", "Dune (4.90), The Hobbit (4.80)"),
        ("Доступ к Dune", "Бесплатный тариф: нет; премиум: да"),
        ("Переход на премиум", "Доступ ранее бесплатного пользователя разрешён"),
        ("Удаление жанра sci-fi", "Удалены 2 книги; остались The Hobbit и Clean Code"),
    ], [WIDTH * .43, WIDTH * .57]))

    h1("5 Выводы")
    body("Реализована электронная библиотека с тремя таблицами в памяти, двумя видами "
         "подписок и двумя критериями поиска. CRUD, агрегаты и топ-N используют STL. "
         "Общий `Library` управляет временем жизни таблиц, а сервисы разделяют чтение "
         "и изменение данных. Фабрики позволяют расширять виды подписок и условия "
         "отбора новым классом и регистрацией без изменения меню. Все 15 тестов прошли, "
         "сборка с требуемыми предупреждениями выполнена без замечаний.")

    h1("6 Список использованных материалов")
    for text in [
        "1. Методические указания к лабораторной работе 6. STL и принципы SOLID. "
        "МАИ, кафедра 806. Редакция от 29 ноября 2026 г. Файл lab_06_stl_containers_student.pdf.",
        "2. README.md лабораторной работы 6, вариант 5: описание архитектуры, правил работы и запуска.",
        "3. Исходный код проекта lab_6: src/entities.*, src/repository.h, src/registry.h, "
        "src/criterion.*, src/library.*, src/main.cpp; тесты tests/test_library.cpp и CMakeLists.txt.",
    ]:
        story.append(p(text, ParagraphStyle("Reference", parent=BODY, firstLineIndent=0, spaceAfter=6)))

    doc.multiBuild(story)
    print(OUTPUT)


if __name__ == "__main__":
    build()
