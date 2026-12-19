//Copyright 2017 Ryan Wick

//This file is part of Bandage

//Bandage is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//Bandage is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

//You should have received a copy of the GNU General Public License
//along with Bandage.  If not, see <http://www.gnu.org/licenses/>.


#include "myprogressdialog.h"
#include "ui_myprogressdialog.h"
#include "../program/globals.h"
#include <QApplication>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QWindow>

MyProgressDialog::MyProgressDialog(QWidget * parent, QString message, bool showCancelButton,
                                   QString cancelButtonText, QString cancelMessage, QString cancelInfoText) :
    QDialog(parent),
    ui(new Ui::MyProgressDialog),
    m_cancelMessage(cancelMessage),
    m_cancelled(false),
    m_quitting(false)
{
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);

    ui->setupUi(this);
    QFont font;
    QFont largeFont;
    largeFont.setPointSize(font.pointSize() * 2);
    ui->messageLabel->setText(message);
    ui->messageLabel->setFont(largeFont);

    ui->cancelWidget->setVisible(showCancelButton);
    ui->cancelButton->setText(cancelButtonText);

    setFixedHeight(sizeHint().height());
    setFixedWidth(sizeHint().width() * 1.2);

    ui->cancelInfoText->setInfoText(cancelInfoText);

    connect(ui->cancelButton, SIGNAL(clicked()), this, SLOT(cancel()));

    //This lets the dialog know if the user quits Bandage.
    qApp->installEventFilter(this);

    //Newer versions of Qt don't use tool windows (like the BLAST search dialog)
    //as the parent of other dialogs' native windows. On a Mac, that puts this
    //dialog underneath the tool window, so set the parent explicitly.
    if (parent != 0 && parent->window()->windowType() == Qt::Tool && parent->window()->windowHandle() != 0)
    {
        winId(); //This ensures that windowHandle() exists.
        windowHandle()->setTransientParent(parent->window()->windowHandle());
    }
}

MyProgressDialog::~MyProgressDialog()
{
    delete ui;
}


void MyProgressDialog::cancel()
{
    ui->messageLabel->setText(m_cancelMessage);
    ui->cancelButton->setEnabled(false);
    m_cancelled = true;
    emit halt();
}


//By default, Escape hides a dialog. Here, that would unlock the window behind
//it while the work is still going, so Escape instead acts like the cancel
//button. If there is no cancel button, Escape does nothing.
void MyProgressDialog::keyPressEvent(QKeyEvent * event)
{
    if (!event->matches(QKeySequence::Cancel))
        QDialog::keyPressEvent(event);
    else
        cancelIfPossible();
}


//Clicking the button does nothing if the user has already cancelled.
void MyProgressDialog::cancelIfPossible()
{
    if (!ui->cancelWidget->isHidden())
        ui->cancelButton->click();
}


//The dialog blocks the window behind it, so it must stay open until the work is
//done. The user can still try to close it (e.g. Alt+F4), so treat that like
//Escape. Code that is finished with the dialog should delete it, not close it.
void MyProgressDialog::closeEvent(QCloseEvent * event)
{
    if (m_quitting)
        QDialog::closeEvent(event);
    else
    {
        event->ignore();
        cancelIfPossible();
    }
}


//Quitting closes all windows, and any window that refuses stops Bandage from
//quitting. So in that case, cancel the work and allow the dialog to close.
bool MyProgressDialog::eventFilter(QObject * object, QEvent * event)
{
    if (object == qApp && event->type() == QEvent::Quit)
    {
        m_quitting = true;
        cancelIfPossible();
    }
    return QDialog::eventFilter(object, event);
}


void MyProgressDialog::setMaxValue(int max)
{
    ui->progressBar->setMaximum(max);
}

void MyProgressDialog::setValue(int value)
{
    ui->progressBar->setValue(value);
}
