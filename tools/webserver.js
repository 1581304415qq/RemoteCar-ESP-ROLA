const express = require('express');
const path = require('path');
const app = express();
const port = 3000;

// 设置静态文件目录
// 这样 Express 会自动处理 public 文件夹下的静态文件
app.use(express.static(path.join(__dirname, 'public')));
app.use(express.json());

// 首页路由，默认返回 index.html
app.get('/', (req, res) => {
    res.sendFile(path.join(__dirname, 'public', 'index.html'));
});

// 设备状态接口
app.get('api/get-device-status', (req, res) => {
    // 模拟设备状态数据
    const deviceStatus = { bluetooth: {
        enabled: true,
        device: undefined
    },
    wifi: {
        enabled: true,
        network: undefined,
        ssid: undefined,
        password: undefined
    },
    camera: {
        enabled: false,
        mode: undefined
    }
    };

    // 发送 JSON 响应
    res.json(deviceStatus);
});

// 可选：接收设备状态上报的 POST 接口
app.post('api/apply-settings', (req, res) => {
    // 获取请求体中的数据
    const deviceData = req.body;

    console.log('接收到设备状态上报:', deviceData);

    // 可以在这里进行数据验证、处理等操作
    res.json({
        status: 'success',
        message: '设备状态已接收',
        receivedData: deviceData
    });
});

// 启动服务器
app.listen(port, () => {
    console.log(`服务器运行在 http://localhost:${port}`);
});