package main
import (
 "encoding/hex"
 "fmt"
 "os"
 "github.com/Rin-coin/go-rinhash/rinhash"
)
func emit(input []byte) {
 digest, err := rinhash.RinHash(input)
 if err != nil || len(digest) != 32 { fmt.Fprintln(os.Stderr, "oracle failed", err); os.Exit(1) }
 fmt.Printf("%s %s\n", hex.EncodeToString(input), hex.EncodeToString(digest))
}
func main() {
 input := make([]byte,80)
 emit(input)
 for i := range input { input[i]=255 }; emit(input)
 for i := range input { input[i]=byte(i) }; emit(input)
 for bit:=0;bit<640;bit++ { input=make([]byte,80);input[bit/8]=1<<uint(bit%8);emit(input) }
 var state uint32=0x72696e31
 for n:=0;n<128;n++ {
  for i:=range input { state^=state<<13;state^=state>>17;state^=state<<5;input[i]=byte(state) }
  emit(input)
 }
}
