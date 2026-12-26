/* 疑似実装スニペット: 実コードではない */
void DoorLock_10ms(void){
  if (VehicleSpeed > 15) { LockAllDoors(); } /* 0xFF=255 も >15 */
}
void Wiper_10ms(void){
  interval = WiperTable[RainSensorLevel]; /* Level=0xFF で範囲外参照の恐れ */
}
void AutoLamp_10ms(void){
  if (AmbientLight < 100) LampOn();
  else if (AmbientLight > 120) LampOff(); /* 遅延なし */
}
void PowerWindow_10ms(void){
  if (MotorCurrent > 8.0f) ReverseWindow(); /* 固定しきい値 */
}
