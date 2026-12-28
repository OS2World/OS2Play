// OS2Play - game library for ArcaOS on top of rpm and yum.
// usage: os2play [--catalogue file] [--shot file.png]
#include <QtWidgets>

struct Game {
    QString id, title, category, package, version, description, license, homepage;
    QString installed;              // "version-release" from rpm, empty if not installed
};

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

static QList<Game> loadCatalogue(const QString &file, QString *error)
{
    QList<Game> games;
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) {
        *error = "Cannot open " + file;
        return games;
    }
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &pe);
    if (pe.error != QJsonParseError::NoError) {
        *error = file + ": " + pe.errorString();
        return games;
    }
    for (const QJsonValue &v : doc.object().value("games").toArray()) {
        const QJsonObject o = v.toObject();
        auto s = [&o](const char *key) { return o.value(QLatin1String(key)).toString(); };
        games.append({s("id"), s("title"), s("category"), s("package"), s("version"),
                      s("description"), s("license"), s("homepage"), QString()});
    }
    return games;
}

// A tile with the title, used until the games have pictures of their own.
static QIcon tile(const Game &g)
{
    QPixmap pm(180, 110);
    pm.fill(QColor::fromHsv(qHash(g.category) % 360, 150, g.installed.isEmpty() ? 90 : 170));
    QPainter p(&pm);
    QFont font = p.font();
    font.setBold(true);
    font.setPointSize(font.pointSize() + 2);
    p.setFont(font);
    p.setPen(Qt::white);
    p.drawText(pm.rect().adjusted(8, 8, -8, -8), Qt::AlignCenter | Qt::TextWordWrap, g.title);
    return QIcon(pm);
}

class Library : public QWidget {
public:
    explicit Library(const QString &catalogue)
    {
        setWindowTitle("OS2Play");
        resize(960, 640);

        search = new QLineEdit;
        search->setPlaceholderText("Search");
        search->setClearButtonEnabled(true);
        category = new QComboBox;
        onlyInstalled = new QCheckBox("Installed only");
        refresh = new QPushButton("New games?");

        grid = new QListWidget;
        grid->setViewMode(QListView::IconMode);
        grid->setIconSize(QSize(180, 110));
        grid->setResizeMode(QListView::Adjust);
        grid->setMovement(QListView::Static);
        grid->setSpacing(8);

        title = new QLabel;
        QFont big = title->font();
        big.setPointSize(big.pointSize() + 6);
        title->setFont(big);
        title->setWordWrap(true);
        info = new QPlainTextEdit;           // scrolls when the description is long
        info->setReadOnly(true);
        info->setFrameShape(QFrame::NoFrame);
        play = new QPushButton("&Play");
        install = new QPushButton("&Install");
        remove = new QPushButton("&Remove");

        log = new QPlainTextEdit;
        log->setReadOnly(true);
        log->setMaximumBlockCount(2000);
        log->setFixedHeight(120);

        auto *top = new QHBoxLayout;
        top->addWidget(search, 1);
        top->addWidget(category);
        top->addWidget(onlyInstalled);
        top->addWidget(refresh);

        auto *details = new QVBoxLayout;
        details->addWidget(title);
        details->addWidget(info, 1);
        details->addWidget(play);
        details->addWidget(install);
        details->addWidget(remove);
        auto *panel = new QWidget;
        panel->setLayout(details);
        panel->setFixedWidth(260);

        auto *middle = new QHBoxLayout;
        middle->addWidget(grid, 1);
        middle->addWidget(panel);

        auto *all = new QVBoxLayout(this);
        all->addLayout(top);
        all->addLayout(middle, 1);
        all->addWidget(log);

        file = catalogue;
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

        fill();
        refreshInstalled();
    }

private:
    void reload()
    {
        QString error;
        games = loadCatalogue(file, &error);
        if (!error.isEmpty())
            log->appendPlainText(error);
        QStringList categories;
        for (const Game &g : games)
            if (!categories.contains(g.category))
                categories << g.category;
        categories.sort();
        const QSignalBlocker block(category);
        category->clear();
        category->addItem("All categories");
        category->addItems(categories);
    }

    Game *current()
    {
        const QListWidgetItem *item = grid->currentItem();
        return item ? &games[item->data(Qt::UserRole).toInt()] : nullptr;
    }

    void fill()
    {
        const QString keep = current() ? current()->id : QString();
        const QString needle = search->text();
        grid->clear();
        for (int i = 0; i < games.size(); i++) {
            const Game &g = games[i];
            if (!needle.isEmpty() && !g.title.contains(needle, Qt::CaseInsensitive)
                && !g.description.contains(needle, Qt::CaseInsensitive))
                continue;
            if (category->currentIndex() > 0 && g.category != category->currentText())
                continue;
            if (onlyInstalled->isChecked() && g.installed.isEmpty())
                continue;
            auto *item = new QListWidgetItem(tile(g), g.installed.isEmpty() ? g.title : g.title + " *", grid);
            item->setData(Qt::UserRole, i);
            item->setSizeHint(QSize(196, 140));
            if (g.id == keep)
                grid->setCurrentItem(item);
        }
        if (!grid->currentItem() && grid->count())
            grid->setCurrentRow(0);
        show_();
    }

    void show_()
    {
        const Game *g = current();
        title->setText(g ? g->title : QString());
        info->setPlainText(g ? QString("%1\n\nCategory: %2\nVersion: %3\nLicence: %4\nPackage: %5\n%6")
                              .arg(g->description, g->category, g->version, g->license, g->package,
                                   g->installed.isEmpty() ? QString("Not installed") : "Installed: " + g->installed)
                        : QString());
        play->setEnabled(g && !g->installed.isEmpty());
        install->setEnabled(g && !busy);
        install->setText(g && !g->installed.isEmpty() ? "Check for update (&I)" : "&Install");
        remove->setEnabled(g && !g->installed.isEmpty() && !busy);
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
            for (Game &g : games)
                g.installed = have.value(g.package);
            fill();
            for (const Game &g : games)
                if (g.id == expect) {
                    const bool ok = g.installed.isEmpty() != expectInstalled;
                    log->appendPlainText(g.title + (expectInstalled ? (ok ? " is installed." : " was NOT installed, see above.")
                                                                    : (ok ? " was removed." : " was NOT removed, see above.")));
                    expect.clear();
                }
            rpm->deleteLater();
        });
        connect(rpm, &QProcess::errorOccurred, this, [this, rpm] {
            log->appendPlainText("rpm: " + rpm->errorString());
        });
        rpm->start(tool("rpm"), {"-qa", "--qf", "%{NAME} %{VERSION}-%{RELEASE}\\n", "os2game-*"});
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

    void run(const QStringList &arguments)
    {
        if (busy)
            return;
        busy = new QProcess(this);
        busy->setProcessChannelMode(QProcess::MergedChannels);
        connect(busy, &QProcess::readyReadStandardOutput, this, [this] {
            log->appendPlainText(QString::fromLocal8Bit(busy->readAllStandardOutput()).trimmed());
        });
        connect(busy, &QProcess::finished, this, [this](int code) {
            if (code)
                log->appendPlainText(QString("yum failed (%1)").arg(code));
            done();
        });
        connect(busy, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
            if (e == QProcess::FailedToStart) {
                log->appendPlainText("yum: " + busy->errorString());
                done();
            }
        });
        log->appendPlainText("> yum " + arguments.join(' '));
        busy->start(tool("yum"), arguments);
        show_();
    }

    void done()
    {
        busy->deleteLater();
        busy = nullptr;
        reload();               // the catalogue package may have changed
        refreshInstalled();
        show_();
    }

    // The game package says where the game is and what starts it.
    void start()
    {
        const Game *g = current();
        if (!g)
            return;
        QFile f(unixPath("/usr/share/os2play/games/" + g->id + ".json"));
        if (!f.open(QIODevice::ReadOnly)) {
            log->appendPlainText("Cannot open " + f.fileName());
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
        if (!QProcess::startDetached(program, args, dir))
            log->appendPlainText("Could not start " + program);
    }

    QList<Game> games;
    QString file;
    QString expect;                 // id of the game yum is working on
    bool expectInstalled = false;
    QPushButton *refresh;
    QProcess *busy = nullptr;
    QLineEdit *search;
    QComboBox *category;
    QCheckBox *onlyInstalled;
    QListWidget *grid;
    QLabel *title;
    QPlainTextEdit *info;
    QPushButton *play, *install, *remove;
    QPlainTextEdit *log;
};

int main(int argc, char **argv)
{
    // rpm and yum need it too, and not every session has it.
    if (qEnvironmentVariableIsEmpty("UNIXROOT"))
        qputenv("UNIXROOT", "C:");
    QApplication app(argc, argv);
    const QStringList args = app.arguments();
    QString catalogue = unixPath("/usr/share/os2play/catalogue.json");
    if (!QFile::exists(catalogue))
        catalogue = app.applicationDirPath() + "/catalogue.json";
    const int c = args.indexOf("--catalogue");
    if (c > 0 && c + 1 < args.size())
        catalogue = args[c + 1];

    Library library(catalogue);
    library.show();

    // For testing: save a picture of the window and quit.
    const int s = args.indexOf("--shot");
    if (s > 0 && s + 1 < args.size())
        QTimer::singleShot(8000, &library, [&] {
            library.grab().save(args[s + 1]);
            app.quit();
        });
    return app.exec();
}
