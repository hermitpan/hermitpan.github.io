(() => {
  const beacon = { wire: "ID 0 → BEACON", text: "协调器发出 BEACON，开启一轮 PLCA 发送机会。" };
  const send = { host: "等待 seq=42", wire: "TO0 · SET 1 →", text: "Linux 在 TO0 发送 SET 1，开始等同序号的回包。" };
  const apply = { lit: true, wire: "MCU 处理请求", text: "MCU 校验命令并点亮 LED，开始本地 3 秒租期。" };
  const timeout = { host: "超时 · 状态未知", wire: "无匹配回包", text: "约 1 秒后，Linux 没收到匹配回包，只能报告状态未知。" };
  const expire = { lit: false, wire: "无新 SET 1", text: "自上次执行 SET 1 起约 3 秒，MCU 自行熄灯；它不会因此自动发一条状态包。" };
  const scenarios = {
    normal: [beacon, send, apply,
      { wire: "← STATE 1 · TO1", text: "在有响应排队的一次 TO1，STM32 发送 STATE 1，并回显 seq=42。" },
      { host: "确认 · 最近回报为亮", wire: "回包已送达", text: "Linux 核对响应与序号后，确认收到 MCU 的亮灯回报。" }, expire],
    replyLost: [beacon, send, apply,
      { wire: "STATE 1 未送达", text: "MCU 在 TO1 发出响应，但这个响应没有到达 Linux。灯仍然亮着。" }, timeout, expire],
    requestLost: [beacon, send,
      { wire: "SET 1 未送达", text: "命令没有到达 MCU，所以 LED 不亮，也没有回包待发。" },
      { wire: "TO1 无业务帧", text: "本轮 MCU 没有响应帧；PLCA 继续给其他节点发送机会。" }, timeout,
      { wire: "无开灯租期", text: "没有收到 SET 1，就没有启动租期。LED 全程保持熄灭。" }],
  };

  for (const lab of document.querySelectorAll("[data-t1s-lab]")) {
    const fields = Object.fromEntries(
      ["case", "next", "reset", "progress", "host", "wire", "node", "led", "step", "log"]
        .map((key) => [key, lab.querySelector(`[data-${key}]`)]),
    );
    let cursor;
    let steps;

    function setLed(lit) {
      fields.node.dataset.lit = String(lit);
      fields.led.textContent = lit ? "LED 点亮" : "LED 熄灭";
    }

    function showProgress() {
      fields.progress.textContent = `${cursor} / ${steps.length} 步`;
      fields.next.disabled = cursor === steps.length;
    }

    function reset() {
      steps = scenarios[fields.case.value];
      cursor = 0;
      fields.host.textContent = "尚未发送";
      fields.wire.textContent = "空闲";
      setLed(false);
      fields.step.textContent = "准备发送 SET 1 · seq=42。点击「单步」开始。";
      fields.log.replaceChildren();
      showProgress();
    }

    fields.next.addEventListener("click", () => {
      const step = steps[cursor++];
      if (step.host) fields.host.textContent = step.host;
      fields.wire.textContent = step.wire;
      if (step.lit !== undefined) setLed(step.lit);
      fields.step.textContent = step.text;
      const item = document.createElement("li");
      item.textContent = step.text;
      fields.log.append(item);
      showProgress();
      if (fields.next.disabled) fields.reset.focus();
    });
    fields.reset.addEventListener("click", reset);
    fields.case.addEventListener("change", reset);
    fields.case.disabled = false;
    fields.reset.disabled = false;
    reset();
  }
})();
