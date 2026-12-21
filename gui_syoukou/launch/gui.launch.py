"""
昇降（段差越え）GUI 用の launch ファイル

  - rosbridge_websocket（既定ポート 9090。rosbridge:=false で起動しない）
  - Web ページを配信する HTTP サーバ（既定ポート 8002。gui_ps4 の 8000・gui_harurobo27 の 8001 とぶつからないようにしている）
  - 起動の 2 秒後に、スマホで開く URL と QR コードをターミナルに表示する
    （QR コードには python3-qrcode が必要: sudo apt install python3-qrcode）

スマホのブラウザで http://<PC の IP>:8002 を開く。
"""

import os
import subprocess

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, ExecuteProcess, OpaqueFunction, TimerAction
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue

# スマホからつながらない仮想インターフェース（Docker など）は表示しない
SKIP_IFACE_PREFIXES = ('docker', 'br-', 'veth', 'virbr', 'lo')


def get_ip_addresses():
    """PC の IPv4 アドレスを [(インターフェース名, IP), ...] で返す。"""
    try:
        out = subprocess.run(['ip', '-4', '-o', 'addr', 'show', 'scope', 'global'],
                             capture_output=True, text=True, timeout=2).stdout
    except (OSError, subprocess.SubprocessError):
        return []
    result = []
    for line in out.splitlines():
        cols = line.split()
        if len(cols) < 4:
            continue
        iface, ip = cols[1], cols[3].split('/')[0]
        if not iface.startswith(SKIP_IFACE_PREFIXES):
            result.append((iface, ip))
    return result


def print_qr(url):
    try:
        import qrcode
    except ImportError:
        print('  （QR コードを表示するには: sudo apt install python3-qrcode）')
        return
    qr = qrcode.QRCode(border=2)
    qr.add_data(url)
    qr.make(fit=True)
    # 黒背景のターミナルでも読めるよう白黒を反転して表示
    qr.print_ascii(invert=True)


def show_url(context, *args, **kwargs):
    http_port = LaunchConfiguration('http_port').perform(context)
    addresses = get_ip_addresses()

    print('\n' + '=' * 60)
    if not addresses:
        print('  IP アドレスが見つかりません。Wi-Fi につながっているか確認してください。')
        print(f'  （つながったら http://<PC の IP>:{http_port} を開く）')
    for iface, ip in addresses:
        url = f'http://{ip}:{http_port}'
        print(f'  ブラウザで開く URL（{iface}）: {url}')
        print_qr(url)
    print('=' * 60 + '\n', flush=True)
    return []


def generate_launch_description():
    web_dir = os.path.join(get_package_share_directory('gui_syoukou'), 'web')

    http_port = LaunchConfiguration('http_port')
    ws_port = LaunchConfiguration('ws_port')

    return LaunchDescription([
        DeclareLaunchArgument('http_port', default_value='8002',
                              description='Web ページを配信するポート'),
        DeclareLaunchArgument('ws_port', default_value='9090',
                              description='rosbridge の WebSocket ポート'),
        DeclareLaunchArgument('qr', default_value='true',
                              description='起動時に URL と QR コードを表示する'),
        DeclareLaunchArgument('rosbridge', default_value='true',
                              description='rosbridge_websocket を起動する（他の GUI と同時に使うときは 1 つ以外 false に）'),

        Node(
            package='rosbridge_server',
            executable='rosbridge_websocket',
            name='rosbridge_websocket',
            output='screen',
            parameters=[{'port': ParameterValue(ws_port, value_type=int),
                         'address': ''}],
            condition=IfCondition(LaunchConfiguration('rosbridge')),
        ),

        ExecuteProcess(
            cmd=['python3', '-m', 'http.server', http_port,
                 '--bind', '0.0.0.0', '--directory', web_dir],
            output='screen',
        ),

        # rosbridge の起動ログに埋もれないよう、少し待ってから表示する
        TimerAction(
            period=2.0,
            actions=[OpaqueFunction(function=show_url)],
            condition=IfCondition(LaunchConfiguration('qr')),
        ),
    ])
