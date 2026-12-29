// No browser or third-party packages needed for these timeline checks.
const {readFileSync} = require('node:fs')
const {join} = require('node:path')
const {runInNewContext} = require('node:vm')
const assert = require('node:assert/strict')
const html = readFileSync(join(__dirname,'..','editor.html'),'utf8')
const script = html.split('<script>')[1].split('</script>')[0]
const ids = {}
for(const match of html.matchAll(/id="(\w+)"/g)) ids[match[1]] = {}
const document = {getElementById:id=>ids[id],querySelectorAll:()=>[]}
const ctx = {document,assert}
runInNewContext(script+`
assert.equal(frame.value,99)
assert.equal(marker([],99),null)
assert.equal(marker([[99,25,50],[101,75,90]],100).join(','),'50,70')
select('red')
assert.equal(frame.value,136)
seek(200)
assert.equal(frame.value,165)
select('purple')
seek(250)
assert.equal(frame.value,250)
video.readyState=3
video.duration=11
stage.getBoundingClientRect=()=>({width:270,height:480,left:0,top:0})
stage.onclick({clientX:135,clientY:200})
assert.equal(points.purple[0].join(','),'250,270,400')
stage.onclick({clientX:100,clientY:180})
assert.equal(points.purple.length,1)
assert.equal(points.purple[0].join(','),'250,200,360')
el('del').onclick()
assert.equal(points.purple.length,0)
el('undo').onclick()
assert.equal(points.purple.length,1)
`,ctx)
console.log('Editor timeline, click mapping and undo passed')
