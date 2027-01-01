// OS2Play - game library for ArcaOS on top of rpm and yum.
// usage: os2play [--catalogue file] [--tab games|news|settings|about] [--lang code] [--shot file.png]
#include <QtWidgets>
#include <functional>

#define OS2PLAY_VERSION "0.7"

struct Game {
    QString id, title, category, package, version, description, license, homepage;
    QString installed;              // "version-release" from rpm, empty if not installed
    QJsonArray controls;            // [keys, what they do] pairs, the game's default keys
};

enum { IndexRole = Qt::UserRole, InstalledRole };

// The languages of the program, each under its own name.  English is the text in this
// file; the others are in lang/<code>.json, built into the program.
static const struct { const char *code; const char *name; } LANGUAGES[] = {
    {"en", "English"},  {"de", "Deutsch"},  {"es", "Español"},  {"fr", "Français"},
    {"it", "Italiano"}, {"nl", "Nederlands"}, {"pt", "Português"}, {"ru", "Русский"},
    {"el", "Ελληνικά"}, {"ja", "日本語"},   {"zh", "中文（简体）"}, {"ko", "한국어"}};
static QJsonObject strings;          // English -> the chosen language
static QString currentLanguage = "en";

static QString T(const QString &english)
{
    const QString text = strings.value(english).toString();
    return text.isEmpty() ? english : text;
}

static bool knownLanguage(const QString &code)
{
    for (const auto &l : LANGUAGES)
        if (code == QLatin1String(l.code))
            return true;
    return false;
}

// Where the choice is kept: %HOME%\.config\OS2Play\OS2Play.ini
static QSettings *settings()
{
    static QSettings s(QSettings::IniFormat, QSettings::UserScope, "OS2Play", "OS2Play");
    return &s;
}

static void loadLanguage(const QString &code)
{
    currentLanguage = code;
    strings = QJsonObject();
    QFile f(":/lang/" + code + ".json");
    if (f.open(QIODevice::ReadOnly))
        strings = QJsonDocument::fromJson(f.readAll()).object();
}

// The saved choice, else the system's language if the program has it, else English.
static QString chosenLanguage()
{
    const QString saved = settings()->value("language").toString();
    if (knownLanguage(saved))
        return saved;
    const QString system = QLocale::system().name().left(2);
    return knownLanguage(system) ? system : QString("en");
}

// OS/2 has no /usr of its own: the RPM world lives below %UNIXROOT%.
static QString unixPath(const QString &path)
{
    return qEnvironmentVariable("UNIXROOT", "C:") + path;
}

static QString tool(const QString &name)
{
    const QString own = unixPath("/usr/bin/" + name);
    return QFile::exists(own + ".exe") ? own + ".exe" : name;
}

static QJsonDocument readJson(const QString &file, QString *error)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) {
        *error = "Cannot open " + file;
        return QJsonDocument();
    }
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &pe);
    if (pe.error != QJsonParseError::NoError)
        *error = file + ": " + pe.errorString();
    return doc;
}

static QList<Game> loadCatalogue(const QString &file, QString *error)
{
    QList<Game> games;
    for (const QJsonValue &v : readJson(file, error).object().value("games").toArray()) {
        const QJsonObject o = v.toObject();
        auto s = [&o](const char *key) { return o.value(QLatin1String(key)).toString(); };
        games.append({s("id"), s("title"), s("category"), s("package"), s("version"),
                      s("description"), s("license"), s("homepage"), QString(),
                      o.value("controls").toArray()});
    }
    return games;
}

static QColor categoryColor(const QString &category)
{
    return QColor::fromHsv(int(qHash(category) % 360), 140, 150);
}

// The program's own mark: a rounded square with a "play" triangle.
static QPixmap logo(int size)
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(0, 0, size, size);
    g.setColorAt(0, QColor(0x4f, 0x9d, 0xff));
    g.setColorAt(1, QColor(0x6a, 0x3f, 0xd1));
    p.setBrush(g);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(0, 0, size, size), size * 0.22, size * 0.22);
    p.setBrush(Qt::white);
    p.drawPolygon(QPolygonF() << QPointF(size * 0.36, size * 0.26) << QPointF(size * 0.76, size * 0.5)
                              << QPointF(size * 0.36, size * 0.74));
    return pm;
}

// The picture of a game, or the first letter of its title if the catalogue has none.
static QPixmap gameIcon(const QString &folder, const Game &g)
{
    QPixmap pm(folder + "/icons/" + g.id + ".png");
    if (!pm.isNull())
        return pm;
    pm = QPixmap(128, 128);
    pm.fill(categoryColor(g.category));
    QPainter p(&pm);
    QFont font = p.font();
    font.setBold(true);
    font.setPixelSize(72);
    p.setFont(font);
    p.setPen(Qt::white);
    p.drawText(pm.rect(), Qt::AlignCenter, g.title.left(1));
    return pm;
}

// One square of the grid: icon, title, and a tick when the game is installed.
class CardDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return QSize(150, 168);
    }

    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setRenderHint(QPainter::SmoothPixmapTransform);
        const QRectF card = QRectF(option.rect).adjusted(3, 3, -3, -3);
        const bool selected = option.state & QStyle::State_Selected;
        const bool hover = option.state & QStyle::State_MouseOver;
        p->setPen(QPen(selected ? QColor(0x4f, 0x9d, 0xff) : QColor(0x3a, 0x41, 0x4d), selected ? 2 : 1));
        p->setBrush(selected ? QColor(0x2c, 0x3a, 0x52) : hover ? QColor(0x30, 0x36, 0x42) : QColor(0x28, 0x2d, 0x37));
        p->drawRoundedRect(card, 10, 10);

        const QRect picture(int(card.center().x()) - 48, int(card.top()) + 12, 96, 96);
        const QPixmap icon = index.data(Qt::DecorationRole).value<QPixmap>();
        const bool installed = index.data(InstalledRole).toBool();
        p->setOpacity(installed ? 1.0 : 0.55);
        p->drawPixmap(picture, icon);
        p->setOpacity(1.0);

        p->setPen(installed ? QColor(0xf0, 0xf2, 0xf5) : QColor(0xa8, 0xaf, 0xbb));
        const QRect text = card.toRect().adjusted(6, 112, -6, -4);
        p->drawText(text, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, index.data(Qt::DisplayRole).toString());

        if (installed) {
            const QPointF c(card.right() - 14, card.top() + 14);
            p->setPen(Qt::NoPen);
            p->setBrush(QColor(0x2f, 0xa8, 0x5a));
            p->drawEllipse(c, 8, 8);
            p->setPen(QPen(Qt::white, 2));
            p->drawPolyline(QPolygonF() << c + QPointF(-4, 0) << c + QPointF(-1, 3) << c + QPointF(4, -3));
        }
        p->restore();
    }
};

class Library : public QWidget {
public:
    explicit Library(const QString &catalogue)
    {
        setWindowTitle("OS2Play");
        setWindowIcon(QIcon(logo(64)));
        resize(1000, 710);
        file = catalogue;
        folder = QFileInfo(catalogue).absolutePath();

        auto *all = new QVBoxLayout(this);
        all->setContentsMargins(6, 6, 6, 6);
        build();
        refreshInstalled();
    }

    // Everything on screen, in the current language.
    void build()
    {
        tabs = new QTabWidget;
        tabs->setDocumentMode(true);
        tabs->addTab(gamesPage(), T("&Games"));
        tabs->addTab(newsPage(), T("&News"));
        tabs->addTab(settingsPage(), T("&Settings"));
        tabs->addTab(aboutPage(), T("&About"));
        layout()->addWidget(tabs);

        reload();

        connect(search, &QLineEdit::textChanged, this, [this] { fill(); });
        connect(category, &QComboBox::currentTextChanged, this, [this] { fill(); });
        connect(onlyInstalled, &QCheckBox::toggled, this, [this] { fill(); });
        connect(grid, &QListWidget::currentRowChanged, this, [this] { show_(); });
        connect(play, &QPushButton::clicked, this, [this] { start(); });
        connect(grid, &QListWidget::itemActivated, this, [this] {
            if (current() && !current()->installed.isEmpty())
                start();
        });
        connect(install, &QPushButton::clicked, this, [this] { yum("install"); });
        connect(remove, &QPushButton::clicked, this, [this] { yum("remove"); });
        connect(refresh, &QPushButton::clicked, this, [this] { run({"-y", "--setopt=metadata_expire=0", "update", "os2play-catalogue"}); });
        connect(check, &QPushButton::clicked, this, [this] { checkVersion(); });
        connect(upgrade, &QPushButton::clicked, this, [this] { upgradeSelf(); });
        connect(tabs, &QTabWidget::currentChanged, this, [this](int tab) {
            if (tab == 3 && !checked)       // look once, the first time About is opened
                checkVersion();
        });
        connect(showLog, &QToolButton::toggled, this, [this](bool on) {
            log->setVisible(on);
            showLog->setText(T(on ? "Hide messages" : "Show messages"));
        });

        fill();
    }

    void changeLanguage(const QString &code)
    {
        settings()->setValue("language", code);
        loadLanguage(code);
        const QString messages = log->toPlainText();
        const bool shown = showLog->isChecked();
        const int installedRows = grid->currentRow();
        delete tabs;
        checkResult.clear();
        build();
        log->setPlainText(messages);
        showLog->setChecked(shown);
        grid->setCurrentRow(installedRows);
        openTab("settings");
    }

    void openTab(const QString &name)
    {
        tabs->setCurrentIndex(qMax(0, QStringList({"games", "news", "settings", "about"}).indexOf(name)));
    }

private:
    QWidget *gamesPage()
    {
        search = new QLineEdit;
        search->setPlaceholderText(T("Search games"));
        search->setClearButtonEnabled(true);
        category = new QComboBox;
        onlyInstalled = new QCheckBox(T("Installed only"));
        refresh = new QPushButton(T("New games?"));

        grid = new QListWidget;
        grid->setViewMode(QListView::IconMode);
        grid->setItemDelegate(new CardDelegate(grid));
        grid->setResizeMode(QListView::Adjust);
        grid->setMovement(QListView::Static);
        grid->setUniformItemSizes(true);
        grid->setSpacing(3);
        grid->setMouseTracking(true);
        grid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        grid->verticalScrollBar()->setSingleStep(40);

        picture = new QLabel;
        picture->setAlignment(Qt::AlignCenter);
        title = new QLabel;
        QFont big = title->font();
        big.setPointSize(big.pointSize() + 5);
        big.setBold(true);
        title->setFont(big);
        title->setWordWrap(true);
        title->setAlignment(Qt::AlignCenter);
        facts = new QLabel;
        facts->setObjectName("facts");
        facts->setWordWrap(true);
        facts->setAlignment(Qt::AlignCenter);
        info = new QTextEdit;                // description and controls; scrolls when long
        info->setReadOnly(true);
        info->setFrameShape(QFrame::NoFrame);
        play = new QPushButton(T("&Play"));
        play->setObjectName("play");
        install = new QPushButton(T("&Install"));
        remove = new QPushButton(T("&Remove"));

        log = new QPlainTextEdit;
        log->setReadOnly(true);
        log->setMaximumBlockCount(2000);
        log->setFixedHeight(120);
        log->hide();
        status = new QLabel;
        status->setObjectName("facts");
        showLog = new QToolButton;
        showLog->setText(T("Show messages"));
        showLog->setCheckable(true);

        auto *top = new QHBoxLayout;
        top->addWidget(search, 1);
        top->addWidget(category);
        top->addWidget(onlyInstalled);
        top->addWidget(refresh);

        auto *details = new QVBoxLayout;
        details->addWidget(picture);
        details->addWidget(title);
        details->addWidget(facts);
        details->addWidget(info, 1);
        details->addWidget(play);
        details->addWidget(install);
        details->addWidget(remove);
        auto *panel = new QWidget;
        panel->setLayout(details);
        panel->setFixedWidth(280);

        auto *middle = new QHBoxLayout;
        middle->addWidget(grid, 1);
        middle->addWidget(panel);

        auto *bottom = new QHBoxLayout;
        bottom->addWidget(status, 1);
        bottom->addWidget(showLog);

        auto *page = new QWidget;
        auto *all = new QVBoxLayout(page);
        all->addLayout(top);
        all->addLayout(middle, 1);
        all->addLayout(bottom);
        all->addWidget(log);
        return page;
    }

    QWidget *newsPage()
    {
        news = new QTextBrowser;
        news->setFrameShape(QFrame::NoFrame);
        news->setOpenExternalLinks(true);
        return news;
    }

    QWidget *settingsPage()
    {
        auto *box = new QComboBox;
        for (const auto &l : LANGUAGES)
            box->addItem(QString::fromUtf8(l.name), QString::fromLatin1(l.code));
        box->setCurrentIndex(box->findData(currentLanguage));
        box->setMinimumWidth(220);
        box->setEnabled(!busy);
        language = box;
        connect(box, &QComboBox::activated, this, [this, box](int i) {
            const QString code = box->itemData(i).toString();
            if (!busy)          // rebuild after the combo has finished with its event
                QTimer::singleShot(0, this, [this, code] { changeLanguage(code); });
        });
        auto *form = new QFormLayout;
        form->addRow(T("Language"), box);
        auto *note = new QLabel(T("Game descriptions and news are in English."));
        note->setObjectName("facts");
        note->setWordWrap(true);
        auto *page = new QWidget;
        auto *all = new QVBoxLayout(page);
        all->setContentsMargins(30, 30, 30, 30);
        all->addLayout(form);
        all->addWidget(note);
        all->addStretch(1);
        return page;
    }

    QWidget *aboutPage()
    {
        auto *mark = new QLabel;
        mark->setPixmap(logo(112));
        mark->setAlignment(Qt::AlignCenter);
        auto *text = new QLabel(
            "<h1>OS2Play</h1><p>" + T("Version %1 (early prototype), Qt %2").arg(OS2PLAY_VERSION, qVersion()) + "</p><p>" +
            T("A game library for ArcaOS and OS/2: browse, install, play and remove freeware and open source games. It installs them with <b>yum</b> and <b>rpm</b>.") +
            "</p><p>" + T("Made by the OS2World community.") + "<br>"
            "<a href=\"https://github.com/OS2World/OS2Play\">github.com/OS2World/OS2Play</a><br>"
            "<a href=\"https://www.os2world.com\">www.os2world.com</a></p><p>" +
            T("OS2Play is under the BSD 3-Clause licence. The games belong to their authors; each keeps its own licence, shown with the game.") + "</p>");
        text->setWordWrap(true);
        text->setMinimumWidth(640);
        text->setAlignment(Qt::AlignCenter);
        text->setOpenExternalLinks(true);
        text->setTextInteractionFlags(Qt::TextBrowserInteraction);
        newer = new QLabel;
        newer->setAlignment(Qt::AlignCenter);
        newer->setWordWrap(true);
        check = new QPushButton(T("&Check for a new version"));
        upgrade = new QPushButton;
        upgrade->setObjectName("play");
        upgrade->hide();
        auto *buttons = new QHBoxLayout;
        buttons->addStretch(1);
        buttons->addWidget(check);
        buttons->addWidget(upgrade);
        buttons->addStretch(1);
        auto *page = new QWidget;
        auto *all = new QVBoxLayout(page);
        all->addStretch(1);
        all->addWidget(mark);
        all->addWidget(text);
        all->addWidget(newer);
        all->addLayout(buttons);
        all->addStretch(2);
        return page;
    }

    // News comes with the catalogue package, newest first.
    void loadNews()
    {
        QString error;
        const QJsonArray items = readJson(folder + "/news.json", &error).object().value("news").toArray();
        QString html;
        for (const QJsonValue &v : items) {
            const QJsonObject o = v.toObject();
            html += QString("<h2 style=\"color:#7fb6ff; margin-bottom:2px\">%1</h2>"
                            "<p style=\"color:#8b93a1; margin-top:0\">%2</p><p>%3</p><hr>")
                        .arg(o.value("title").toString().toHtmlEscaped(), o.value("date").toString().toHtmlEscaped(),
                             o.value("text").toString().toHtmlEscaped().replace("\n", "<br>"));
        }
        news->setHtml(html.isEmpty() ? "<p>" + T("No news yet. \"New games?\" on the Games tab fetches it.").toHtmlEscaped() + "</p>" : html);
    }

    void reload()
    {
        QString error;
        games = loadCatalogue(file, &error);
        for (Game &g : games)       // what rpm last said; a fresh answer follows after yum
            g.installed = installedPackages.value(g.package);
        if (!error.isEmpty())
            message(error);
        icons.clear();
        for (const Game &g : games)
            icons.insert(g.id, gameIcon(folder, g));
        QStringList categories;
        for (const Game &g : games)
            if (!categories.contains(g.category))
                categories << g.category;
        categories.sort();
        const QSignalBlocker block(category);
        category->clear();
        category->addItem(T("All categories"));
        for (const QString &c : categories)
            category->addItem(T(c), c);
        loadNews();
    }

    void message(const QString &text)
    {
        log->appendPlainText(text);
    }

    Game *current()
    {
        const QListWidgetItem *item = grid->currentItem();
        return item ? &games[item->data(IndexRole).toInt()] : nullptr;
    }

    void fill()
    {
        const QString keep = current() ? current()->id : QString();
        const QString needle = search->text();
        grid->clear();
        int installed = 0;
        for (int i = 0; i < games.size(); i++) {
            const Game &g = games[i];
            installed += !g.installed.isEmpty();
            if (!needle.isEmpty() && !g.title.contains(needle, Qt::CaseInsensitive)
                && !g.description.contains(needle, Qt::CaseInsensitive))
                continue;
            if (category->currentIndex() > 0 && g.category != category->currentData().toString())
                continue;
            if (onlyInstalled->isChecked() && g.installed.isEmpty())
                continue;
            auto *item = new QListWidgetItem(g.title, grid);
            item->setData(Qt::DecorationRole, icons.value(g.id));
            item->setData(IndexRole, i);
            item->setData(InstalledRole, !g.installed.isEmpty());
            if (g.id == keep)
                grid->setCurrentItem(item);
        }
        if (!grid->currentItem() && grid->count())
            grid->setCurrentRow(0);
        status->setText(T("%1 games, %2 installed, %3 shown").arg(games.size()).arg(installed).arg(grid->count()));
        show_();
    }

    // The text under the facts: what the game is, then its keys.
    static QString about(const Game &g)
    {
        QString html = "<p>" + g.description.toHtmlEscaped() + "</p>";
        if (g.controls.isEmpty())
            return html;
        auto row = [](const QString &keys, const QString &what, const QString &color) {
            return QString("<tr><td style=\"color:%3\"><b>%1</b></td><td style=\"color:%3\">%2</td></tr>")
                .arg(keys.toHtmlEscaped(), what.toHtmlEscaped(), color);
        };
        html += "<p style=\"color:#8b93a1\">" + T("CONTROLS") + "</p><table width=\"100%\" cellspacing=\"0\" cellpadding=\"2\">";
        for (const QJsonValue &v : g.controls)
            html += row(v.toArray().at(0).toString(), v.toArray().at(1).toString(), "#e6e9ef");
        html += row("Alt+Enter", T("Full screen"), "#8b93a1") + row("Ctrl+X", T("Quit"), "#8b93a1");
        return html + "</table>";
    }

    void show_()
    {
        const Game *g = current();
        picture->setPixmap(g ? icons.value(g->id).scaled(72, 72, Qt::KeepAspectRatio, Qt::SmoothTransformation)
                             : QPixmap());
        title->setText(g ? g->title : QString());
        facts->setText(g ? QString("%1  |  %2  |  %3\n%4").arg(T(g->category), g->version, g->license,
                               g->installed.isEmpty() ? T("Not installed") : T("Installed %1").arg(g->installed))
                         : QString());
        info->setHtml(g ? about(*g) : QString());
        play->setEnabled(g && !g->installed.isEmpty());
        install->setEnabled(g && !busy);
        install->setText(T(g && !g->installed.isEmpty() ? "Check for update (&I)" : "&Install"));
        remove->setEnabled(g && !g->installed.isEmpty() && !busy);
        showVersion();
    }

    // The buttons and the line under the About text.
    void showVersion()
    {
        const QVersionNumber running = QVersionNumber::fromString(OS2PLAY_VERSION);
        const bool restart = QVersionNumber::fromString(installedSelf) > running;
        const bool update = !restart && QVersionNumber::fromString(available) > running;
        if (restart)
            newer->setText(T("Version %1 is installed. Restart OS2Play to use it.").arg(installedSelf));
        else if (update)
            newer->setText(T("Version %1 is available.").arg(available));
        else
            newer->setText(checkResult);
        upgrade->setText(T(restart ? "&Restart now" : "&Update and restart"));
        upgrade->setVisible(restart || update);
        upgrade->setEnabled(!busy);
        check->setEnabled(!busy);
    }

    void checkVersion()
    {
        if (busy) {
            checkResult = T("yum is busy. Check again when it has finished.");
            showVersion();
            return;
        }
        checked = true;
        checkResult = T("Looking for a new version...");
        available.clear();
        // Only what yum lists counts: its exit code does not always get through, and a
        // failed run may list nothing.
        run({"--setopt=metadata_expire=0", "list", "os2play"}, [this](int code, const QString &output) {
            QVersionNumber best;
            const QStringList lines = output.split('\n');
            for (const QString &line : lines) {
                const QStringList f = line.simplified().split(' ');
                if (f.size() >= 2 && f[0].startsWith("os2play.")) {
                    const QVersionNumber v = QVersionNumber::fromString(f[1].section('-', 0, 0));
                    if (v > best) {
                        best = v;
                        available = v.toString();
                    }
                }
            }
            if (best.isNull()) {
                checkResult = T("Could not check. See the messages on the Games tab.");
                message(T("yum failed (%1)").arg(code));
            } else {
                checkResult = T("You have the newest version.");
            }
        }, false);
    }

    static bool newerThanRunning(const QString &version)
    {
        return QVersionNumber::fromString(version) > QVersionNumber::fromString(OS2PLAY_VERSION);
    }

    static QString installedVersion()
    {
        QProcess rpm;
        rpm.start(tool("rpm"), {"-q", "--qf", "%{VERSION}", "os2play"});
        rpm.waitForFinished(60000);
        return QString::fromLocal8Bit(rpm.readAllStandardOutput()).trimmed();
    }

    void upgradeSelf()
    {
        if (newerThanRunning(installedSelf)) {
            restartSelf();
            return;
        }
        checkResult = T("Updating...");
        available.clear();
        run({"-y", "--setopt=metadata_expire=0", "update", "os2play", "os2play-catalogue"},
            [this](int code, const QString &) {
                if (newerThanRunning(installedVersion())) {
                    restartSelf();
                } else {
                    checkResult = T("The update failed. See the messages on the Games tab.");
                    message(T("yum failed (%1)").arg(code));
                }
            });
    }

    // OS/2 would hand a new process the program still in memory, so a shell waits until this
    // one has gone, then starts it in a session of its own and ends.
    void restartSelf()
    {
        const QString program = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
        const QString script = "while kill -0 $1 2>/dev/null; do sleep 1; done; sleep 2; "
                               "\"${COMSPEC:-cmd.exe}\" /c start \"$2\" --tab about";
        if (QProcess::startDetached(tool("sh"), {"-c", script, "sh",
                                    QString::number(QCoreApplication::applicationPid()), program})) {
            quitting = true;
            qApp->quit();
        } else {
            checkResult = T("Please close OS2Play and start it again.");
            showVersion();
        }
    }

    void refreshInstalled()
    {
        auto *rpm = new QProcess(this);
        connect(rpm, &QProcess::finished, this, [this, rpm] {
            QHash<QString, QString> have;
            const QStringList lines = QString::fromLocal8Bit(rpm->readAllStandardOutput()).split('\n');
            for (const QString &line : lines) {
                const QStringList f = line.trimmed().split(' ');
                if (f.size() == 2)
                    have.insert(f[0], f[1]);
            }
            installedPackages = have;
            for (Game &g : games)
                g.installed = have.value(g.package);
            installedSelf = have.value("os2play").section('-', 0, 0);
            fill();
            for (const Game &g : games)
                if (g.id == expect) {
                    const bool ok = g.installed.isEmpty() != expectInstalled;
                    message(T(expectInstalled ? (ok ? "%1 is installed." : "%1 was NOT installed, see above.")
                                              : (ok ? "%1 was removed." : "%1 was NOT removed, see above."))
                                .arg(g.title));
                    expect.clear();
                }
            rpm->deleteLater();
        });
        connect(rpm, &QProcess::errorOccurred, this, [this, rpm] {
            message("rpm: " + rpm->errorString());
        });
        rpm->start(tool("rpm"), {"-qa", "--qf", "%{NAME} %{VERSION}-%{RELEASE}\\n", "os2*"});
    }

    void yum(const QString &action)
    {
        const Game *g = current();
        if (!g)
            return;
        const QString verb = action == "install" && !g->installed.isEmpty() ? QString("update") : action;
        expect = verb == "update" ? QString() : g->id;
        expectInstalled = verb == "install";
        run({"-y", verb, g->package});
    }

    using Result = std::function<void(int code, const QString &output)>;

    void run(const QStringList &arguments, const Result &after = Result(), bool showMessages = true)
    {
        if (busy)
            return;
        busy = new QProcess(this);
        busy->setProcessChannelMode(QProcess::MergedChannels);
        output.clear();
        connect(busy, &QProcess::readyReadStandardOutput, this, [this] {
            const QString text = QString::fromLocal8Bit(busy->readAllStandardOutput());
            output += text;
            message(text.trimmed());
        });
        connect(busy, &QProcess::finished, this, [this, after](int code) {
            output += QString::fromLocal8Bit(busy->readAllStandardOutput());
            if (after)
                after(code, output);
            else if (code)
                message(T("yum failed (%1)").arg(code));
            done();
        });
        connect(busy, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart) {
                message("yum: " + busy->errorString());
                checkResult = T("Could not run yum.");
                done();
            }
        });
        if (showMessages)
            showLog->setChecked(true);      // yum takes a while: let people watch it
        message("> yum " + arguments.join(' '));
        language->setEnabled(false);
        busy->start(tool("yum"), arguments);
        show_();
    }

    void done()
    {
        busy->deleteLater();
        busy = nullptr;
        if (quitting)           // nothing new to show, and it would delay the restart
            return;
        language->setEnabled(true);
        reload();               // the catalogue package may have changed
        fill();
        refreshInstalled();
    }

    // The game package says where the game is and what starts it.
    void start()
    {
        const Game *g = current();
        if (!g)
            return;
        QFile f(unixPath("/usr/share/os2play/games/" + g->id + ".json"));
        if (!f.open(QIODevice::ReadOnly)) {
            message(T("Cannot open %1").arg(f.fileName()));
            showLog->setChecked(true);
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        QString dir = o.value("dir").toString();
        dir.replace("/@unixroot", qEnvironmentVariable("UNIXROOT"));
        QString program = dir + "/" + o.value("run").toString();
        QStringList args;
        if (program.endsWith(".cmd", Qt::CaseInsensitive)) {
            args << "/c" << QDir::toNativeSeparators(program);
            program = qEnvironmentVariable("COMSPEC", "cmd.exe");
        }
        if (!QProcess::startDetached(program, args, dir)) {
            message(T("Could not start %1").arg(program));
            showLog->setChecked(true);
        }
    }

    QList<Game> games;
    QHash<QString, QString> installedPackages;
    QHash<QString, QPixmap> icons;
    QString file, folder;
    QString expect;                 // id of the game yum is working on
    bool expectInstalled = false;
    QString output;                 // what the running yum has printed
    QString installedSelf, available, checkResult;
    bool checked = false, quitting = false;
    QLabel *newer;
    QPushButton *check, *upgrade;
    QProcess *busy = nullptr;
    QTabWidget *tabs;
    QComboBox *language;
    QTextBrowser *news;
    QPushButton *refresh;
    QLineEdit *search;
    QComboBox *category;
    QCheckBox *onlyInstalled;
    QListWidget *grid;
    QLabel *picture, *title, *facts, *status;
    QTextEdit *info;
    QPushButton *play, *install, *remove;
    QToolButton *showLog;
    QPlainTextEdit *log;
};

static void darkTheme(QApplication &app)
{
    app.setStyle(QStyleFactory::create("Fusion"));
    const QColor window(0x1e, 0x22, 0x2a), base(0x23, 0x27, 0x30), button(0x2f, 0x35, 0x41),
                 text(0xe6, 0xe9, 0xee), accent(0x4f, 0x9d, 0xff), dim(0x74, 0x7c, 0x8a);
    QPalette p;
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, window);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, button);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, accent);
    p.setColor(QPalette::PlaceholderText, dim);
    p.setColor(QPalette::ToolTipBase, base);
    p.setColor(QPalette::ToolTipText, text);
    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, dim);
    app.setPalette(p);
    app.setStyleSheet(
        "QTabBar::tab { padding: 6px 22px; border: none; border-bottom: 3px solid transparent; color: #a8afbb; }"
        "QTabBar::tab:selected { color: white; border-bottom: 3px solid #4f9dff; }"
        "QPushButton, QLineEdit, QComboBox, QToolButton { min-height: 24px; }"
        "QPushButton#play { background: #2f7de1; color: white; font-weight: bold; min-height: 32px;"
        "                   border: none; border-radius: 5px; }"
        "QPushButton#play:hover { background: #4f9dff; }"
        "QPushButton#play:disabled { background: #343a46; color: #747c8a; }"
        "QLabel#facts { color: #8b93a1; }");
}

int main(int argc, char **argv)
{
    // rpm and yum need it too, and not every session has it.
    if (qEnvironmentVariableIsEmpty("UNIXROOT"))
        qputenv("UNIXROOT", "C:");
    QApplication app(argc, argv);
    darkTheme(app);
    const QStringList args = app.arguments();
    auto option = [&args](const char *name) {
        const int i = args.indexOf(QLatin1String(name));
        return i > 0 && i + 1 < args.size() ? args[i + 1] : QString();
    };
    QString catalogue = unixPath("/usr/share/os2play/catalogue.json");
    if (!QFile::exists(catalogue))
        catalogue = app.applicationDirPath() + "/catalogue.json";
    if (!option("--catalogue").isEmpty())
        catalogue = option("--catalogue");

    const QString lang = option("--lang");
    loadLanguage(knownLanguage(lang) ? lang : chosenLanguage());

    Library library(catalogue);
    library.openTab(option("--tab"));
    library.show();

    // For testing: save a picture of the window and quit.
    const QString shot = option("--shot");
    if (!shot.isEmpty())
        QTimer::singleShot(8000, &library, [&] {
            library.grab().save(shot);
            app.quit();
        });
    return app.exec();
}
