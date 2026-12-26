auto Cartridge::RTC::irqLevel(bool value) -> void {
  cpu.irqLevel(CPU::Interrupt::Cartridge, value);
}

auto Cartridge::RTC::readSerial() -> n8 {
  n8 correct = outBuffer;
  n8 data;
  for(auto _ : range(8)) {
    data >>= 1;
    data |= readSIO() << 7;
    writeSCK(0);
    writeSCK(1);
    writeSCK(0);
  }
  return data;
}

auto Cartridge::RTC::writeSerial(n8 data) -> void {
  n8 prevData = data;
  for(auto _ : range(8)) {
    writeSIO(data & 0x01);
    writeSCK(0);
    writeSCK(1);
    writeSCK(0);
    data >>= 1;
  }
}

auto Cartridge::RTC::controlRead() -> n8 {
  n8 data = 0;
  data.bit(0,3) = command;
  data.bit(4)   = active;
  data.bit(7)   = ready;
  return data;
}

auto Cartridge::RTC::controlWrite(n5 data) -> void {
  command = data.bit(0,3);
  active = data.bit(4);

  if(active) {
    writeCS(0);
    writeCS(1);
    writeSerial(0b0110 << 4 | command);
    switch(command & 0x0E) {
    case 0x00:  // RESET
      active = 0;
      break;
    case 0x02:  // ALARM_FLAG
      index = 0;
      break;
    case 0x04:  // DATETIME
      index = 0;
      break;
    case 0x06:  // TIME
      index = 0;
      break;
    case 0x08:  // ALARM
      index = 0;
      break;
    case 0x0A:  // no-op
      index = 0;
      break;
    }
  }

  ready = 1;
  if(active &&  command.bit(0)) fetch();
  if(active && !command.bit(0)) write(fetchedData);
}

auto Cartridge::RTC::fetch() -> void {
  n8 data = 0;

  switch(command & 0x0E) {
    case 0x02:  // STATUS
      data = readSerial();
      index = 1;
      active = 0;
      break;
    case 0x04:  // DATETIME
      data = readSerial();
      if(++index >= 7) active = 0;
      break;
    case 0x06:  // TIME
      data = readSerial();
      if(++index >= 3) active = 0;
      break;
    case 0x08:  // ALARM
      data = readSerial();
      if(++index >= 2) active = 0;
      break;
    case 0x0A:  // no-op
      data = readSerial();
      if(++index >= 2) active = 0;
      break;
  }

  ready = 1;
  fetchedData = data;
}

auto Cartridge::RTC::read() -> n8 {
  n8 data = fetchedData;

  if(!active) ready = 0;
  if(active && command.bit(0)) fetch();

  return data;
}

auto Cartridge::RTC::write(n8 data) -> void {
  fetchedData = data;

  if(!active) ready = 0;
  if(active && !command.bit(0)) {
    writeSerial(data);
    switch(command & 0x0E) {
    case 0x02:  // STATUS
      active = 0;
      break;
    case 0x04:  // DATETIME
      if(++index >= 7) active = 0;
      break;
    case 0x06:  // TIME
      if(++index >= 3) active = 0;
      break;
    case 0x08:  // ALARM
      if(++index >= 2) active = 0;
      break;
    case 0x0A:   // no-op
      if(++index >= 2) active = 0;
      break;
    default:
      active = 0;
      break;
    }
  }
}

auto Cartridge::RTC::power() -> void {
  S3511A::power();
  Thread::create(32'768, std::bind_front(&Cartridge::RTC::main, this));
  
  command = 0;
  active = 0;
  ready = 0;
  index = 0;
  fetchedData = 0xFF;
}

auto Cartridge::RTC::reset() -> void {
  S3511A::reset();
  Thread::destroy();
}

auto Cartridge::RTC::main() -> void {
  if(++counter == 0) tickSecond();
  checkAlarm();
  step(1);
}

auto Cartridge::RTC::step(u32 clocks) -> void {
  Thread::step(clocks);
  synchronize(cpu);
}

