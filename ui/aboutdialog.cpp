//Copyright 2017 Ryan Wick

//This file is part of Bandage.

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


#include "aboutdialog.h"
#include "ui_aboutdialog.h"
#include <QApplication>
#include <QEvent>

AboutDialog::AboutDialog(QWidget *parent) :
    QDialog(parent, Qt::WindowTitleHint | Qt::WindowCloseButtonHint),
    ui(new Ui::AboutDialog)
{
    ui->setupUi(this);
    updateIcon();

    //Make the word 'Bandage' a larger font size.
    QFont font;
    font.setPointSize(font.pointSize() * 2);
    ui->titleLabel->setFont(font);

    QString versionCopyrightText = "<html><head/><body><p>Version: " + QApplication::applicationVersion() + "</p><p>Copyright © 2026 Ryan Wick</p><p><a href=\"http://rrwick.github.io/Bandage/\"><span style=\" text-decoration: underline;\">http://rrwick.github.io/Bandage/</span></a></p></body></html>";
    ui->versionCopyrightLabel->setText(versionCopyrightText);

    layout()->setSizeConstraint(QLayout::SetFixedSize);
}


void AboutDialog::updateIcon()
{
    const bool dark = palette().window().color().lightness() < palette().windowText().color().lightness();
    ui->iconLabel->setPixmap(QPixmap(dark ? ":/icons/about-dark.png" : ":/icons/about-light.png"));
}


void AboutDialog::changeEvent(QEvent * event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
    {
        updateIcon();

        // Qt resolves link colours when it parses the rich text.
        for (QLabel * label : {ui->versionCopyrightLabel, ui->aboutLabel})
        {
            const QString text = label->text();
            label->clear();
            label->setText(text);
        }
    }
}


AboutDialog::~AboutDialog()
{
    delete ui;
}
