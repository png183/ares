auto S3511A::serialize(serializer& s) -> void {
  s(ram);

  s(cs);
  s(sio);
  s(sck);
  s(inBuffer);
  s(outBuffer);
  s(shift);
  s(index);
  s(rwSelect);
  s(regSelect);
  s(cmdLatched);
  s(counter);
}
