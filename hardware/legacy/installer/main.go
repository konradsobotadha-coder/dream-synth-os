// SPDX-License-Identifier: GPL-3.0-only
// Local-only launcher. No device I/O; browser owns the Web MIDI permission.
package main

import (
 "embed"
 "fmt"
 "io/fs"
 "log"
 "net"
 "net/http"
 "os"
 "os/exec"
 "runtime"
 "strings"
 "time"
)

//go:embed site
var content embed.FS

func handler(site fs.FS, host string) http.Handler {
 files:=http.FileServer(http.FS(site))
 return http.HandlerFunc(func(w http.ResponseWriter,r *http.Request){
  if r.Host!=host {http.Error(w,"Invalid host",http.StatusForbidden);return}
  if r.Method!="GET" && r.Method!="HEAD" {http.Error(w,"Read-only server",http.StatusMethodNotAllowed);return}
  if strings.Contains(r.URL.Path,"..") {http.NotFound(w,r);return}
  w.Header().Set("Content-Security-Policy","default-src 'self'; script-src 'self'; style-src 'self'; connect-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'")
  w.Header().Set("X-Content-Type-Options","nosniff")
  w.Header().Set("Referrer-Policy","no-referrer")
  w.Header().Set("Cache-Control","no-store")
  if strings.HasSuffix(r.URL.Path,".mjs")||strings.HasSuffix(r.URL.Path,".js"){w.Header().Set("Content-Type","text/javascript; charset=utf-8")}
  files.ServeHTTP(w,r)
 })
}
func main(){
 site,err:=fs.Sub(content,"site");if err!=nil{log.Fatal(err)}
 listener,err:=net.Listen("tcp4","127.0.0.1:0");if err!=nil{log.Fatal(err)}
 host:=listener.Addr().String();url:="http://"+host+"/"
 fmt.Println("Dream Synth OS - local installer")
 fmt.Println("Keep this window open until the installation finishes.")
 fmt.Println("Open in Chrome or Edge:",url)
 var cmd *exec.Cmd
 switch runtime.GOOS {
 case "windows":cmd=exec.Command("rundll32.exe","url.dll,FileProtocolHandler",url)
 case "darwin":cmd=exec.Command("open",url)
 }
 if cmd!=nil{if err=cmd.Start();err!=nil{fmt.Fprintln(os.Stderr,"Open the URL manually:",err)}}
 server:=&http.Server{Handler:handler(site,host),ReadHeaderTimeout:5*time.Second}
 log.Fatal(server.Serve(listener))
}
