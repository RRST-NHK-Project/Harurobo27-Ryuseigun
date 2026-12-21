cmake_minimum_required(VERSION 3.8)
project(gui_syoukou)

find_package(ament_cmake REQUIRED)

# Web ページと launch ファイルを share/gui_syoukou にインストール
install(DIRECTORY launch web
  DESTINATION share/${PROJECT_NAME})

ament_package()
