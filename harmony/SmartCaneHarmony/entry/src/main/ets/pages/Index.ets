interface DeviceInfo {
  id: string;
  name: string;
  holder: string;
  phone: string;
  status: string;
  address: string;
  lat: number;
  lng: number;
  lastSeen: string;
}

interface AlarmInfo {
  id: string;
  type: string;
  title: string;
  level: string;
  status: string;
  time: string;
  tick: number;
}

interface ContactInfo {
  name: string;
  phone: string;
}

const demoDevice: DeviceInfo = {
  id: 'CANE-DEMO-000001',
  name: '智能盲杖演示机',
  holder: '爷爷',
  phone: '13600000000',
  status: '在线',
  address: '广东省广州市越秀区中山五路附近',
  lat: 23.128933,
  lng: 113.264342,
  lastSeen: '2026-07-04 22:59:20'
};

@Entry
@Component
struct Index {
  @State page: string = 'devices';
  @State previousPage: string = 'devices';
  @State selectedAlarmId: string = '';
  @State holderName: string = '爷爷';
  @State holderPhone: string = '13600000000';
  @State bindDeviceId: string = 'CANE-DEMO-000001';
  @State bindSecret: string = '';
  @State bindNickname: string = '智能盲杖演示机';
  @State broker: string = '10.199.232.249';
  @State mqttPort: string = '1883';
  @State topic: string = 'rk2206/alarm';
  @State mqttState: string = '未连接';
  @State messageCount: number = 0;
  @State lastTick: string = '暂无';
  @State serviceRunning: boolean = false;
  @State contacts: ContactInfo[] = [
    { name: '监护人 1', phone: '13800000000' },
    { name: '监护人 2', phone: '13900000000' },
    { name: '监护人 3', phone: '13700000000' }
  ];
  @State alarms: AlarmInfo[] = [
    {
      id: 'LOCAL-001',
      type: 'SOS',
      title: 'SOS 紧急求助',
      level: '高',
      status: '待处理',
      time: '2026-07-04 22:59:20',
      tick: 82629
    },
    {
      id: 'LOCAL-002',
      type: 'IMPACT',
      title: '跌倒/撞击报警',
      level: '高',
      status: '待处理',
      time: '2026-07-04 22:31:28',
      tick: 2335010
    }
  ];

  build() {
    Column() {
      if (this.page === 'devices') {
        this.DevicesPage()
      } else if (this.page === 'bind') {
        this.BindPage()
      } else if (this.page === 'detail') {
        this.DetailPage()
      } else if (this.page === 'alarms') {
        this.AlarmsPage()
      } else if (this.page === 'alarmDetail') {
        this.AlarmDetailPage()
      } else if (this.page === 'status') {
        this.StatusPage()
      } else if (this.page === 'location') {
        this.LocationPage()
      } else if (this.page === 'holder') {
        this.HolderPage()
      } else if (this.page === 'contacts') {
        this.ContactsPage()
      } else if (this.page === 'mqtt') {
        this.MqttPage()
      }
    }
    .width('100%')
    .height('100%')
    .backgroundColor('#F8FAFC')
  }

  @Builder
  PageTitle(title: string, backTarget: string = '') {
    Row({ space: 12 }) {
      if (backTarget.length > 0) {
        Button('‹')
          .width(42)
          .height(42)
          .fontSize(26)
          .fontColor('#2563EB')
          .backgroundColor('#FFFFFF')
          .border({ width: 1, color: '#D1D5DB' })
          .onClick(() => {
            this.page = backTarget;
          })
      }
      Text(title)
        .fontSize(32)
        .fontWeight(FontWeight.Bold)
        .fontColor('#111827')
        .layoutWeight(1)
    }
    .width('100%')
    .padding({ left: 20, right: 20, top: 28, bottom: 14 })
    .backgroundColor('#FFFFFF')
  }

  @Builder
  DevicesPage() {
    this.PageTitle('智能盲杖')
    Scroll() {
      Column({ space: 14 }) {
        this.HeroCard()
        this.DeviceCard()
        this.SectionTitle('快捷入口')
        Row({ space: 10 }) {
          this.SmallNavButton('绑定设备', 'bind')
          this.SmallNavButton('监护人', 'contacts')
        }
        Row({ space: 10 }) {
          this.SmallNavButton('持有者信息', 'holder')
          this.SmallNavButton('设备联调', 'mqtt')
        }
        this.AlarmActions()
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  HeroCard() {
    Column({ space: 8 }) {
      Text('监护看板')
        .fontSize(22)
        .fontWeight(FontWeight.Bold)
        .fontColor('#FFFFFF')
      Text(`监护对象：${this.holderName}`)
        .fontSize(16)
        .fontColor('#E0ECFF')
      Text(`持有者电话：${this.holderPhone}`)
        .fontSize(16)
        .fontColor('#E0ECFF')
      Text(`当前位置：${demoDevice.address}`)
        .fontSize(16)
        .fontColor('#E0ECFF')
      Text(`最后上报：${demoDevice.lastSeen}`)
        .fontSize(16)
        .fontColor('#E0ECFF')
    }
    .width('100%')
    .padding(20)
    .borderRadius(18)
    .linearGradient({
      angle: 135,
      colors: [['#0F172A', 0.0], ['#2563EB', 1.0]]
    })
  }

  @Builder
  DeviceCard() {
    Column({ space: 10 }) {
      Row() {
        Text(demoDevice.name)
          .fontSize(22)
          .fontWeight(FontWeight.Bold)
          .fontColor('#1F2937')
          .layoutWeight(1)
        this.StatusPill(demoDevice.status, '#047857', '#D1FAE5')
      }
      Text(`设备编号：${demoDevice.id}`).fontSize(15).fontColor('#4B5563')
      Text(`位置：${demoDevice.address}`).fontSize(15).fontColor('#4B5563')
      Text(`坐标：纬度 ${demoDevice.lat.toFixed(6)}，经度 ${demoDevice.lng.toFixed(6)}`).fontSize(15).fontColor('#4B5563')
      Text(`最近报警：${this.alarms.length > 0 ? this.alarms[0].type : '暂无'}`).fontSize(15).fontColor('#4B5563')
      Button('打开设备详情')
        .width('100%')
        .height(46)
        .backgroundColor('#2563EB')
        .onClick(() => {
          this.page = 'detail';
        })
    }
    .width('100%')
    .padding(18)
    .backgroundColor('#FFFFFF')
    .borderRadius(18)
    .border({ width: 1, color: '#E5E7EB' })
  }

  @Builder
  DetailPage() {
    this.PageTitle('设备详情', 'devices')
    Scroll() {
      Column({ space: 14 }) {
        this.InfoCard('设备信息', [
          `设备名称：${demoDevice.name}`,
          `设备编号：${demoDevice.id}`,
          `持有者：${this.holderName}`,
          `持有者电话：${this.holderPhone}`,
          `状态：${demoDevice.status}`,
          `当前位置：${demoDevice.address}`,
          `最后上报：${demoDevice.lastSeen}`
        ])
        this.SectionTitle('可进入功能')
        Row({ space: 10 }) {
          this.SmallNavButton('查看报警', 'alarms')
          this.SmallNavButton('设备状态', 'status')
        }
        Row({ space: 10 }) {
          this.SmallNavButton('查看位置', 'location')
          this.SmallNavButton('联系人', 'contacts')
        }
        this.SectionTitle('演示报警入口')
        this.AlarmActions()
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  BindPage() {
    this.PageTitle('绑定设备', 'devices')
    Scroll() {
      Column({ space: 14 }) {
        this.SectionTitle('设备绑定信息')
        this.InputCard()
        this.InfoCard('说明', [
          '当前为本地演示绑定流程。',
          '正式后端接入后，设备编号、绑定密钥、持有者信息应提交给后端。',
          '返回设备列表后，本地演示数据会继续展示。'
        ])
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  InputCard() {
    Column({ space: 12 }) {
      TextInput({ text: this.bindDeviceId, placeholder: '设备编号 deviceId' })
        .height(48)
        .onChange((value: string) => {
          this.bindDeviceId = value;
        })
      TextInput({ text: this.bindSecret, placeholder: '绑定密钥 bindSecret' })
        .height(48)
        .onChange((value: string) => {
          this.bindSecret = value;
        })
      TextInput({ text: this.bindNickname, placeholder: '设备备注名' })
        .height(48)
        .onChange((value: string) => {
          this.bindNickname = value;
        })
      TextInput({ text: this.holderName, placeholder: '持有者姓名' })
        .height(48)
        .onChange((value: string) => {
          this.holderName = value;
        })
      TextInput({ text: this.holderPhone, placeholder: '持有者电话' })
        .height(48)
        .type(InputType.PhoneNumber)
        .onChange((value: string) => {
          this.holderPhone = value;
        })
      Button('保存并返回')
        .width('100%')
        .height(46)
        .backgroundColor('#2563EB')
        .onClick(() => {
          this.page = 'devices';
        })
    }
    .width('100%')
    .padding(18)
    .backgroundColor('#FFFFFF')
    .borderRadius(18)
    .border({ width: 1, color: '#E5E7EB' })
  }

  @Builder
  AlarmsPage() {
    this.PageTitle('报警记录', 'detail')
    Scroll() {
      Column({ space: 12 }) {
        ForEach(this.alarms, (alarm: AlarmInfo) => {
          this.AlarmListItem(alarm)
        }, (alarm: AlarmInfo) => alarm.id)
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  AlarmListItem(alarm: AlarmInfo) {
    Column({ space: 8 }) {
      Row() {
        Text(alarm.title)
          .fontSize(20)
          .fontWeight(FontWeight.Bold)
          .fontColor('#1F2937')
          .layoutWeight(1)
        this.StatusPill(alarm.type, alarm.type === 'SOS' ? '#DC2626' : '#C2410C', alarm.type === 'SOS' ? '#FEE2E2' : '#FFEDD5')
      }
      Text(`设备：${demoDevice.name}`).fontSize(15).fontColor('#4B5563')
      Text(`时间：${alarm.time}`).fontSize(15).fontColor('#4B5563')
      Text(`位置：${demoDevice.address}`).fontSize(15).fontColor('#4B5563')
      Button('查看详情')
        .width('100%')
        .height(42)
        .backgroundColor('#2563EB')
        .onClick(() => {
          this.selectedAlarmId = alarm.id;
          this.page = 'alarmDetail';
        })
    }
    .width('100%')
    .padding(16)
    .backgroundColor('#FFFFFF')
    .borderRadius(18)
    .border({ width: 1, color: '#E5E7EB' })
  }

  @Builder
  AlarmDetailPage() {
    this.PageTitle('报警详情', 'alarms')
    Scroll() {
      Column({ space: 14 }) {
        Column({ space: 10 }) {
          Text(this.currentAlarm().title)
            .fontSize(24)
            .fontWeight(FontWeight.Bold)
            .fontColor(this.currentAlarm().type === 'SOS' ? '#DC2626' : '#F97316')
          Text(`报警类型：${this.currentAlarm().type}`).fontSize(17).fontColor('#374151')
          Text(`报警等级：${this.currentAlarm().level}`).fontSize(17).fontColor('#374151')
          Text(`时间：${this.currentAlarm().time}`).fontSize(17).fontColor('#374151')
          Text(`状态：${this.currentAlarm().status}`).fontSize(17).fontColor('#374151')
          Text(`位置：${demoDevice.address}`).fontSize(17).fontColor('#374151')
          Text(`三位监护人同步通知：${this.configuredContactCount()} / 3 已配置`).fontSize(17).fontColor('#374151')
          Button('我已知晓')
            .width('100%')
            .height(46)
            .backgroundColor('#2563EB')
            .onClick(() => {
              this.markAlarmAck(this.currentAlarm().id);
            })
        }
        .width('100%')
        .padding(18)
        .backgroundColor('#FFF7ED')
        .borderRadius(18)
        .border({ width: 1, color: '#FDBA74' })
        this.SectionTitle('处理记录')
        this.InfoCard('本地记录', [
          '已在本机生成演示报警。',
          '正式版本应由后端生成报警时间与处理记录。',
          '点击“我已知晓”后，本地状态会变更为已知晓。'
        ])
        Row({ space: 10 }) {
          this.SmallNavButton('查看位置', 'location')
          this.SmallNavButton('联系人', 'contacts')
        }
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  StatusPage() {
    this.PageTitle('设备状态', 'detail')
    Scroll() {
      Column({ space: 14 }) {
        this.InfoCard('只读状态', [
          `设备编号：${demoDevice.id}`,
          `设备状态：${demoDevice.status}`,
          `当前位置：${demoDevice.address}`,
          `绑定监护人：${this.configuredContactCount()} / 3`,
          `最后上报：${demoDevice.lastSeen}`
        ])
        this.InfoCard('传感器状态', [
          'GPS：已接入演示坐标',
          'MQTT：联调页配置后等待接入',
          '报警类型：SOS / IMPACT',
          'LOW / MED：本地障碍提醒，不进入正式报警'
        ])
        Row({ space: 10 }) {
          this.SmallNavButton('查看位置', 'location')
          this.SmallNavButton('报警记录', 'alarms')
        }
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  LocationPage() {
    this.PageTitle('查看位置', 'detail')
    Scroll() {
      Column({ space: 14 }) {
        Column({ space: 10 }) {
          Text('当前位置')
            .fontSize(22)
            .fontWeight(FontWeight.Bold)
            .fontColor('#1F2937')
          Text(demoDevice.address)
            .fontSize(24)
            .fontWeight(FontWeight.Bold)
            .fontColor('#374151')
          Text(`纬度：${demoDevice.lat.toFixed(6)}`).fontSize(18).fontColor('#4B5563')
          Text(`经度：${demoDevice.lng.toFixed(6)}`).fontSize(18).fontColor('#4B5563')
          Text(`更新时间：${demoDevice.lastSeen}`).fontSize(18).fontColor('#4B5563')
          Text('已获取具体位置').fontSize(18).fontColor('#059669')
        }
        .width('100%')
        .padding(18)
        .backgroundColor('#EFF6FF')
        .borderRadius(18)
        .border({ width: 1, color: '#D1D5DB' })

        Row({ space: 10 }) {
          Button('复制位置')
            .layoutWeight(1)
            .height(46)
            .backgroundColor('#2563EB')
          Button('外部地图打开')
            .layoutWeight(1)
            .height(46)
            .backgroundColor('#FFFFFF')
            .fontColor('#2563EB')
            .border({ width: 1, color: '#6B7280' })
        }

        Column({ space: 10 }) {
          Text('内置示意地图')
            .fontSize(22)
            .fontWeight(FontWeight.Bold)
          Text('不依赖在线地图服务，确保演示时能显示定位点。').fontSize(15).fontColor('#4B5563')
          this.BuiltInMap()
        }
        .width('100%')
        .padding(14)
        .backgroundColor('#EFF6FF')
        .borderRadius(18)
        .border({ width: 1, color: '#D1D5DB' })
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  BuiltInMap() {
    Stack() {
      Column()
        .width('100%')
        .height(260)
        .backgroundColor('#DFF3FF')
        .borderRadius(18)
      Row()
        .width('115%')
        .height(30)
        .backgroundColor('#FFFFFF')
        .rotate({ angle: -12 })
        .border({ width: 1, color: '#CBD5E1' })
      Row()
        .width('120%')
        .height(24)
        .backgroundColor('#FFFFFF')
        .rotate({ angle: 42 })
        .border({ width: 1, color: '#CBD5E1' })
      Column()
        .width(96)
        .height(72)
        .backgroundColor('#DCFCE7')
        .position({ x: 22, y: 26 })
      Column()
        .width(118)
        .height(72)
        .backgroundColor('#FFF7ED')
        .position({ x: 210, y: 44 })
      Text('●')
        .fontSize(42)
        .fontColor('#2563EB')
        .position({ x: '48%', y: '42%' })
      Column({ space: 4 }) {
        Text(demoDevice.address)
          .fontSize(14)
          .fontWeight(FontWeight.Bold)
          .fontColor('#1F2937')
        Text(`纬度 ${demoDevice.lat.toFixed(6)}，经度 ${demoDevice.lng.toFixed(6)}`)
          .fontSize(12)
          .fontColor('#4B5563')
      }
      .padding(10)
      .backgroundColor('#FFFFFF')
      .borderRadius(12)
      .position({ x: 14, y: 178 })
    }
    .width('100%')
    .height(260)
    .clip(true)
  }

  @Builder
  HolderPage() {
    this.PageTitle('持有者信息', 'devices')
    Scroll() {
      Column({ space: 14 }) {
        Column({ space: 12 }) {
          TextInput({ text: this.holderName, placeholder: '持有者姓名' })
            .height(48)
            .onChange((value: string) => {
              this.holderName = value;
            })
          TextInput({ text: this.holderPhone, placeholder: '持有者手机号' })
            .height(48)
            .type(InputType.PhoneNumber)
            .onChange((value: string) => {
              this.holderPhone = value;
            })
          Button('保存')
            .width('100%')
            .height(46)
            .backgroundColor('#2563EB')
            .onClick(() => {
              this.page = 'devices';
            })
        }
        .width('100%')
        .padding(18)
        .backgroundColor('#FFFFFF')
        .borderRadius(18)
        .border({ width: 1, color: '#E5E7EB' })
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  ContactsPage() {
    this.PageTitle('监护联系人', 'devices')
    Scroll() {
      Column({ space: 14 }) {
        ForEach([0, 1, 2], (index: number) => {
          this.ContactEditor(index)
        }, (index: number) => index.toString())
        this.InfoCard('说明', [
          '演示模式下，本地联系人用于展示三位监护人配置状态。',
          '正式后端模式应由后端返回 familyCount / maxFamilyCount。'
        ])
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  ContactEditor(index: number) {
    Column({ space: 10 }) {
      Text(`监护人 ${index + 1}`)
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
      TextInput({ text: this.contacts[index].name, placeholder: '姓名' })
        .height(48)
        .onChange((value: string) => {
          this.contacts[index].name = value;
        })
      TextInput({ text: this.contacts[index].phone, placeholder: '手机号' })
        .height(48)
        .type(InputType.PhoneNumber)
        .onChange((value: string) => {
          this.contacts[index].phone = value;
        })
    }
    .width('100%')
    .padding(18)
    .backgroundColor('#FFFFFF')
    .borderRadius(18)
    .border({ width: 1, color: '#E5E7EB' })
  }

  @Builder
  MqttPage() {
    this.PageTitle('设备同步测试', 'devices')
    Scroll() {
      Column({ space: 14 }) {
        Column({ space: 12 }) {
          Text('连接配置')
            .fontSize(22)
            .fontWeight(FontWeight.Bold)
          TextInput({ text: this.broker, placeholder: 'Broker / IP' })
            .height(48)
            .enabled(!this.serviceRunning)
            .onChange((value: string) => {
              this.broker = value;
            })
          TextInput({ text: this.mqttPort, placeholder: '端口' })
            .height(48)
            .type(InputType.Number)
            .enabled(!this.serviceRunning)
            .onChange((value: string) => {
              this.mqttPort = value;
            })
          TextInput({ text: this.topic, placeholder: 'Topic' })
            .height(48)
            .enabled(!this.serviceRunning)
            .onChange((value: string) => {
              this.topic = value;
            })
          Button('保存连接配置')
            .width('100%')
            .height(46)
            .backgroundColor('#2563EB')
            .enabled(!this.serviceRunning)
            .onClick(() => {
              this.mqttState = `已保存：${this.broker}:${this.mqttPort}`;
            })
          if (this.serviceRunning) {
            Text('修改 Broker 前请先停止前台监听。').fontSize(14).fontColor('#C2410C')
          }
        }
        .width('100%')
        .padding(18)
        .backgroundColor('#FFFFFF')
        .borderRadius(18)
        .border({ width: 1, color: '#E5E7EB' })

        Column({ space: 8 }) {
          Text('报警通道状态')
            .fontSize(22)
            .fontWeight(FontWeight.Bold)
          this.StatusPill(this.serviceRunning ? '前台服务运行中' : '前台服务未运行', this.serviceRunning ? '#047857' : '#92400E', this.serviceRunning ? '#D1FAE5' : '#FEF3C7')
          Text(`MQTT 状态：${this.mqttState}`).fontSize(16).fontColor('#4B5563')
          Text(`网络状态：当前网络可用`).fontSize(16).fontColor('#4B5563')
          Text(`当前模式：直连 MQTT 设备联调模式`).fontSize(16).fontColor('#4B5563')
          Text(`正式模式：后端 WebSocket + 系统推送，当前为预留说明`).fontSize(16).fontColor('#4B5563')
          Text(`Broker：${this.broker}:${this.mqttPort}`).fontSize(16).fontColor('#4B5563')
          Text(`Topic：${this.topic}`).fontSize(16).fontColor('#4B5563')
          Text(`消息计数：${this.messageCount}`).fontSize(16).fontColor('#4B5563')
          Text(`最近 tick：${this.lastTick}`).fontSize(16).fontColor('#4B5563')
          Text('正式报警：SOS、IMPACT；忽略：LOW、MED、其他本地障碍提醒。').fontSize(16).fontColor('#4B5563')
        }
        .width('100%')
        .padding(18)
        .backgroundColor('#EFF6FF')
        .borderRadius(18)
        .border({ width: 1, color: '#D1D5DB' })

        Row({ space: 10 }) {
          Button(this.serviceRunning ? '前台监听运行中' : '启动前台监听')
            .layoutWeight(1)
            .height(46)
            .backgroundColor('#16A34A')
            .enabled(!this.serviceRunning)
            .onClick(() => {
              this.serviceRunning = true;
              this.mqttState = `正在连接 MQTT：${this.broker}:${this.mqttPort}`;
            })
          Button('停止监听')
            .layoutWeight(1)
            .height(46)
            .backgroundColor('#FFFFFF')
            .fontColor('#2563EB')
            .border({ width: 1, color: '#6B7280' })
            .onClick(() => {
              this.serviceRunning = false;
              this.mqttState = '已请求停止前台服务';
            })
        }

        this.SectionTitle('报警通道自检')
        this.InfoCard('自检结果', [
          '网络可用：正常',
          '通知权限：待真机接入',
          `前台监听服务：${this.serviceRunning ? '运行中' : '未运行'}`,
          `MQTT 已连接：${this.serviceRunning ? '等待消息' : '未连接'}`,
          `已收到测试消息：${this.messageCount > 0 ? '是' : '否'}`
        ])

        this.SectionTitle('测试消息')
        Row({ space: 10 }) {
          Button('模拟 SOS')
            .layoutWeight(1)
            .height(46)
            .backgroundColor('#DC2626')
            .onClick(() => {
              this.mockAlarm('SOS');
            })
          Button('模拟 IMPACT')
            .layoutWeight(1)
            .height(46)
            .backgroundColor('#F97316')
            .onClick(() => {
              this.mockAlarm('IMPACT');
            })
        }

        this.SectionTitle('测试步骤')
        this.InfoCard('联调步骤', [
          `确认手机、RK2206 和 MQTT Broker ${this.broker}:${this.mqttPort} 处于同一可互通网络。`,
          '点击“启动前台监听服务”。',
          '按下 RK2206 的 SOS，或触发 IMPACT。',
          '收到 {"device":"rk2206","alarm":"SOS/IMPACT","tick":123456} 后进入报警记录。',
          '正式产品应采用 RK2206 -> MQTT -> 后端 -> WebSocket/系统推送 -> App。'
        ])
      }
      .width('100%')
      .padding(16)
    }
    .layoutWeight(1)
  }

  @Builder
  AlarmActions() {
    Column({ space: 10 }) {
      Text('报警演示')
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
      Row({ space: 10 }) {
        Button('模拟 SOS')
          .layoutWeight(1)
          .height(46)
          .backgroundColor('#DC2626')
          .onClick(() => {
            this.mockAlarm('SOS');
          })
        Button('模拟 IMPACT')
          .layoutWeight(1)
          .height(46)
          .backgroundColor('#F97316')
          .onClick(() => {
            this.mockAlarm('IMPACT');
          })
      }
    }
    .width('100%')
    .padding(18)
    .backgroundColor('#FFFFFF')
    .borderRadius(18)
    .border({ width: 1, color: '#E5E7EB' })
  }

  @Builder
  SectionTitle(text: string) {
    Text(text)
      .fontSize(20)
      .fontWeight(FontWeight.Bold)
      .fontColor('#111827')
      .width('100%')
      .padding({ top: 4, bottom: 2 })
  }

  @Builder
  StatusPill(text: string, color: string, bg: string) {
    Text(text)
      .fontSize(14)
      .fontColor(color)
      .padding({ left: 10, right: 10, top: 5, bottom: 5 })
      .backgroundColor(bg)
      .borderRadius(14)
  }

  @Builder
  InfoCard(title: string, lines: string[]) {
    Column({ space: 8 }) {
      Text(title)
        .fontSize(20)
        .fontWeight(FontWeight.Bold)
        .fontColor('#1F2937')
      ForEach(lines, (line: string) => {
        Text(line)
          .fontSize(16)
          .fontColor('#4B5563')
      }, (line: string) => line)
    }
    .width('100%')
    .padding(18)
    .backgroundColor('#FFFFFF')
    .borderRadius(18)
    .border({ width: 1, color: '#E5E7EB' })
  }

  @Builder
  SmallNavButton(label: string, target: string) {
    Button(label)
      .layoutWeight(1)
      .height(46)
      .backgroundColor('#FFFFFF')
      .fontColor('#2563EB')
      .border({ width: 1, color: '#6B7280' })
      .onClick(() => {
        this.previousPage = this.page;
        this.page = target;
      })
  }

  currentAlarm(): AlarmInfo {
    const found = this.alarms.find((item: AlarmInfo) => item.id === this.selectedAlarmId);
    if (found !== undefined) {
      return found;
    }
    return this.alarms[0];
  }

  configuredContactCount(): number {
    return this.contacts.filter((item: ContactInfo) => item.phone.length > 0).length;
  }

  markAlarmAck(id: string): void {
    this.alarms = this.alarms.map((item: AlarmInfo) => {
      if (item.id === id) {
        return {
          id: item.id,
          type: item.type,
          title: item.title,
          level: item.level,
          status: '已知晓',
          time: item.time,
          tick: item.tick
        };
      }
      return item;
    });
  }

  mockAlarm(type: string): void {
    const tick = Math.floor(Math.random() * 9000000) + 100000;
    const alarm: AlarmInfo = {
      id: `LOCAL-${Date.now()}`,
      type: type,
      title: type === 'SOS' ? 'SOS 紧急求助' : '跌倒/撞击报警',
      level: '高',
      status: '待处理',
      time: demoDevice.lastSeen,
      tick: tick
    };
    this.alarms = [alarm].concat(this.alarms);
    this.selectedAlarmId = alarm.id;
    this.messageCount += 1;
    this.lastTick = tick.toString();
    this.mqttState = `已收到 ${type}`;
    this.page = 'alarmDetail';
  }
}
