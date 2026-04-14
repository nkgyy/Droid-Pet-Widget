#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include<QPainter>
#include<QMouseEvent>
#include<QPoint>
#include <QSystemTrayIcon>
#include <QAction>
#include <QMenu>
#include <QMovie>
#include <QTimer>
#include <QMediaPlayer>//音乐
#include <QAudioOutput>
#include <QCursor>//跟随鼠标

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

protected:
    void paintEvent(QPaintEvent*event) override;
    //处理鼠标指令
    void mousePressEvent(QMouseEvent*event) override;
    void mouseMoveEvent(QMouseEvent*event) override;
    void mouseReleaseEvent(QMouseEvent*event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private slots:
    void on_stay_triggered();

    void on_happy_triggered();

    void on_hidden_triggered();

    void on_esc_triggered();

    void on_move_triggered();

    void on_music_triggered();

    void on_cute_triggered();

    void on_jump_triggered();

    void playMusic1();
    void playMusic2();
    void playMusic3();

    void on_actionLock_triggered(bool checked);

    void on_actionFollowMouse_triggered(bool checked);
    void followMouse(); //定时器触发的跟随逻辑
    void on_actionShowDesktop_triggered();

private:
    Ui::MainWindow *ui;
    bool m_isDragging = false;
    QPoint m_dragOffset;//记录偏移（确定位置）
    //隐藏窗口
    QSystemTrayIcon *trayIcon;
    QMenu *trayMenu;
    QAction *showAction;
    bool isPetVisible = true;
    QMovie *m_movie;

    QAction *unlockAction;  // 托盘解锁动作
    bool m_isLocked = false;// 锁定状态

    QMediaPlayer *m_player;//音乐
    QAudioOutput *m_audioOutput;

    bool m_isFollowing = false;  // 是否开启跟随
    QTimer *m_followTimer = nullptr; // 定时更新位置的定时器

    //电量显示
    QTimer *battery_timer;
    int battery_level;
    bool is_charging;
};

#endif // MAINWINDOW_H
