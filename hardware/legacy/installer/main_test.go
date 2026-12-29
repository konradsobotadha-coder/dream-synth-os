// SPDX-License-Identifier: GPL-3.0-only
package main
import("net/http/httptest";"testing";"testing/fstest";"strings")
func TestLocalOnly(t *testing.T){
 h:=handler(fstest.MapFS{"index.html":{Data:[]byte("Dream Synth")},"install.mjs":{Data:[]byte("export {};")}},"127.0.0.1:1234")
 for _,case_:=range []struct{method,host,path string;code int}{{"GET","127.0.0.1:1234","/install.mjs",200},{"POST","127.0.0.1:1234","/",405},{"GET","evil.example","/",403}}{
  r:=httptest.NewRequest(case_.method,"http://"+case_.host+case_.path,nil);w:=httptest.NewRecorder();h.ServeHTTP(w,r)
  if w.Code!=case_.code{t.Fatalf("status %d, want %d",w.Code,case_.code)}
  if case_.code==200&&(!strings.Contains(w.Header().Get("Content-Type"),"javascript")||!strings.Contains(w.Header().Get("Content-Security-Policy"),"connect-src 'self'")){t.Fatal("missing content security headers")}
 }
}
