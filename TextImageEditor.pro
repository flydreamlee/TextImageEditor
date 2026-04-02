QT += core gui widgets

CONFIG += c++17

TARGET = TextImageEditor
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    editorscene.cpp \
    textitem.cpp \
    ribbon.cpp

HEADERS += \
    mainwindow.h \
    editorscene.h \
    textitem.h \
    ribbon.h
