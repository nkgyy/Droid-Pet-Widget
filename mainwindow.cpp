#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QPainter>
#include<Windows.h>
#include <QShortcut>
#include <QKeySequence>
#include <QProcess>
#include <QTimer>
#include <QCursor>
#include <cmath>
#include <QPixmap>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    //让窗口透明无边框

    //音乐播放初始化
    m_player = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);
    m_player->setAudioOutput(m_audioOutput);
    m_audioOutput->setVolume(0.5); // 音量50%
    // 连接停止音乐按钮
    connect(ui->stopmusic, &QAction::triggered, this, [this](){
        m_player->stop(); // 停止音乐
    });

    setWindowFlags(Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint| Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground,true);//透明
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent, false);

    setFixedSize(200,200);//大小

    this->addAction(ui->stay);
    this->addAction(ui->move);
    this->addAction(ui->jump);
    this->addAction(ui->happy);
    this->addAction(ui->cute);
    this->addAction(ui->music);
    this->addAction(ui->hidden);
    this->addAction(ui->esc);

    // 加载桌宠 GIF
    m_movie = new QMovie(":/stay.gif");
    m_movie->setScaledSize(QSize(160, 160));
    ui->labelPet->setMovie(m_movie);

    m_movie->start();


    //创建托盘菜单
    trayMenu = new QMenu(this);
    showAction = new QAction("显示宠物", this);
    unlockAction = new QAction("解锁", this);
    trayMenu->addAction(unlockAction);
    trayMenu->addAction(showAction);
    trayMenu->addAction("退出", this, &MainWindow::close);

    //创建托盘图标
    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setContextMenu(trayMenu);
    trayIcon->setIcon(QIcon::fromTheme("computer")); // 系统默认图标
    trayIcon->show();

    //托盘菜单功能
    connect(showAction, &QAction::triggered, this,[this]()  {
        isPetVisible = true;
        show();       // 显示窗口
        update();     // 重绘宠物
    });

    //解锁功能
    connect(unlockAction, &QAction::triggered, this, [this](){
        this->setAttribute(Qt::WA_TransparentForMouseEvents, false);
        m_isLocked = false;
        ui->actionLock->setVisible(true);
    });

    // 手动连接音乐菜单的信号
    connect(ui->music1, &QAction::triggered, this, &MainWindow::playMusic1);
    connect(ui->music2, &QAction::triggered, this, &MainWindow::playMusic2);
    connect(ui->music3, &QAction::triggered, this, &MainWindow::playMusic3);

    //跟随鼠标功能初始化
    // 初始化定时器：每50ms更新一次位置，丝滑不卡顿
    m_followTimer = new QTimer(this);
    connect(m_followTimer, &QTimer::timeout, this, &MainWindow::followMouse);
    m_followTimer->start(20); // 启动定时器（默认不跟随，仅定时检查）

    //电量显示 【修复完整版】
    battery_timer = new QTimer(this);
    connect(battery_timer, &QTimer::timeout, this, [this](){
        SYSTEM_POWER_STATUS s;
        // 获取系统电源状态
        if (!GetSystemPowerStatus(&s)) {
            return; // 获取失败，直接返回
        }

        // 处理系统返回的异常电量值（255=未知）
        battery_level = s.BatteryLifePercent;
        if (battery_level == 255) {
            battery_level = 100; // 异常时默认显示满电
        }

        // 是否充电
        is_charging = (s.ACLineStatus == 1);

        // 分4档切换图片（严格对应你的4张电池图）
        QString pic;
        if(battery_level <= 25) {
            pic = ":/battery_25.png";    // 1格电
        } else if(battery_level <= 50) {
            pic = ":/battery_50.png";   // 2格电
        } else if(battery_level <= 75) {
            pic = ":/battery_75.png";   // 3格电
        } else {
            pic = ":/battery_100.png";  // 4格满电
        }

        // 加载并显示图片（固定尺寸，保证显示）
        QPixmap pix(pic);
        if (!pix.isNull()) { // 图片加载成功才显示
            ui->label_battery->setPixmap(pix.scaled(45, 35, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }

        // 充电悬浮提示
        ui->label_battery->setToolTip(is_charging ? "充电中 ⚡" : "");
    });
    // 1秒刷新一次，实时更新
    battery_timer->start(1000);
}

MainWindow::~MainWindow()
{
    delete ui;
}

//识别鼠标按下
void MainWindow::mousePressEvent(QMouseEvent *event)
{

    if (m_isLocked) {
        return;
    }// 锁定状态不处理

    if (event->button() == Qt::LeftButton) {
        // 圆心 = 窗口中心
        QPoint center = this->rect().center();
        int dx = event->pos().x() - center.x();
        int dy = event->pos().y() - center.y();

        // 距离平方 < 半径平方 → 点在圆内
        int radius = this->width()/2 - 10;
        if (dx*dx + dy*dy <= radius*radius) {
            m_isDragging = true;
            m_dragOffset = event->globalPosition().toPoint() - frameGeometry().topLeft();
        }
    }
    QMainWindow::mousePressEvent(event);
}

//识别鼠标拖动
void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isLocked) {
        return;
    }// 锁定状态不处理


    if (m_isDragging) {
        move(event->globalPosition().toPoint() - m_dragOffset);
    }
    QMainWindow::mouseMoveEvent(event);
}

//识别鼠标释放
void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_isLocked) {
        return;
    }// 锁定状态不处理


    if (event->button() == Qt::LeftButton) {
        m_isDragging = false;
    }
    QMainWindow::mouseReleaseEvent(event);
}

// 桌宠右键菜单
void MainWindow::contextMenuEvent(QContextMenuEvent *event)
{
    if (m_isLocked) {
        return;
    }// 锁定状态不处理

    // 创建主菜单
    QMenu mainMenu(this);

    //整合6个动画动作
    QMenu *petMenu = mainMenu.addMenu("动作");
    petMenu->addAction(ui->stay);
    petMenu->addAction(ui->move);
    petMenu->addAction(ui->jump);
    petMenu->addAction(ui->happy);
    petMenu->addAction(ui->cute);
    petMenu->addAction(ui->music);

    //音乐子菜单
    QMenu *musicMenu = mainMenu.addMenu("音乐");
    musicMenu->addAction(ui->music1);
    musicMenu->addAction(ui->music2);
    musicMenu->addAction(ui->music3);
    musicMenu->addSeparator();
    musicMenu->addAction(ui->stopmusic);

    //跟随鼠标
    mainMenu.addAction(ui->actionFollowMouse);

    mainMenu.addSeparator(); // 分隔线
    mainMenu.addAction(ui->actionLock);//锁定
    mainMenu.addAction(ui->actionShowDesktop);//回桌面
    mainMenu.addAction(ui->hidden);  // 隐藏
    mainMenu.addAction(ui->esc);     // 退出

    // 在鼠标位置弹出菜单
    mainMenu.exec(event->globalPos());
}

void MainWindow::paintEvent(QPaintEvent*){


}//绘制图


void MainWindow::on_stay_triggered()
{
    m_movie->stop();
    m_movie->setFileName(":/stay.gif");
    m_movie->start();
}


void MainWindow::on_happy_triggered()
{
    m_movie->stop();
    m_movie->setFileName(":/happy.gif");
    m_movie->start();
}


void MainWindow::on_hidden_triggered()
{
    this->hide();
}


void MainWindow::on_esc_triggered()
{
    this->close();
}


void MainWindow::on_move_triggered()
{
    m_movie->stop();
    m_movie->setFileName(":/move.gif");
    m_movie->start();
}


void MainWindow::on_music_triggered()
{
    m_movie->stop();
    m_movie->setFileName(":/music.gif");
    m_movie->start();
}


void MainWindow::on_cute_triggered()
{
    m_movie->stop();
    m_movie->setFileName(":/cute.gif");
    m_movie->start();
}


void MainWindow::on_jump_triggered()
{
    m_movie->stop();
    m_movie->setFileName(":/jump.gif");
    m_movie->start();
}

void MainWindow::playMusic1()
{
    m_movie->stop();
    m_movie->setFileName(":/music.gif");
    m_movie->start();
    m_player->setSource(QUrl("qrc:/music1.mp3"));
    m_player->play();
}

void MainWindow::playMusic2()
{
    m_movie->stop();
    m_movie->setFileName(":/music.gif");
    m_movie->start();
    m_player->setSource(QUrl("qrc:/music2.mp3"));
    m_player->play();
}

void MainWindow::playMusic3()
{
    m_movie->stop();
    m_movie->setFileName(":/music.gif");
    m_movie->start();
    m_player->setSource(QUrl("qrc:/music3.mp3"));
    m_player->play();
}

//右键锁定窗口
void MainWindow::on_actionLock_triggered(bool checked)
{
    Q_UNUSED(checked);
    this->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_isLocked = true;
    ui->actionLock->setVisible(false);

    // 额外保障：强制隐藏所有可能的交互
    this->setFocusPolicy(Qt::NoFocus);
    this->setAttribute(Qt::WA_TransparentForMouseEvents, true);
}

#include <Windows.h>  // 放在文件最顶部 #include 区域

// 一键回到桌面（最终版，全Windows兼容）
void MainWindow::on_actionShowDesktop_triggered()
{
    // 调用系统显示桌面，完美兼容 Win10/Win11
    QProcess::startDetached("explorer.exe", QStringList() << "shell:::{3080F90D-D7AD-11D9-BD98-0000947B0257}");
}

// 跟随鼠标核心逻辑
void MainWindow::followMouse()
{
    if (m_isLocked || m_isDragging || !isVisible() || !m_isFollowing) {
        return;
    }

    QPoint mousePos = QCursor::pos();
    QPoint winPos = frameGeometry().topLeft();
    QPoint center = winPos + rect().center();

    int dx = mousePos.x() - center.x();
    int dy = mousePos.y() - center.y();
    int distSq = dx*dx + dy*dy;

    // 距离小于10px就不挪，彻底杜绝抖动
    if (distSq < 100)
        return;

    // 步长加大 = 更快；系数更平滑 = 更跟手
    double speed = 10;  // 速度：数字越大追得越快
    double dist = sqrt(distSq);
    int mx = qRound(dx / dist * speed);
    int my = qRound(dy / dist * speed);

    move(winPos.x() + mx, winPos.y() + my);
}
void MainWindow::on_actionFollowMouse_triggered(bool checked)
{
    m_isFollowing = checked;
    if (m_isFollowing) {
        on_move_triggered(); //调用移动动画
    }
    else {
        on_stay_triggered(); //调用待机动画
    }
}

