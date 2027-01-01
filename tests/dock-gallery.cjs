// Offline smoke check of the real gallery script and all render references.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict'),path=require('node:path');
const root=path.resolve(__dirname,'../docs');
const html=fs.readFileSync(path.join(root,'dock-review.html'),'utf8');
const buttons=['mirror','local','independent'].map(mode=>({dataset:{mode},setAttribute(k,v){this[k]=v;}}));
const nodes={};
const get=id=>nodes[id]??={};
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0],{document:{getElementById:get,querySelectorAll:()=>buttons}});
for(const b of buttons){
    b.onclick();
    assert.equal(buttons.filter(el=>el['aria-pressed']==='true').length,1);
    assert.equal(b['aria-pressed'],'true');
    const file=fs.readFileSync(path.join(root,get('shot').src));
    assert.equal(file.toString('ascii',1,4),'PNG');
    assert.equal(file.readUInt32BE(16),960);
    assert.equal(file.readUInt32BE(20),800);
}
for(let screen=0;screen<3;screen++)for(let flags=0;flags<8;flags++){
    get('screen').value=screen;
    get('hide').checked=!!(flags&1);
    get('reveal').checked=!!(flags&2);
    get('start').checked=!!(flags&4);
    get('screen').onchange();
    assert.equal(get('result').textContent.includes('hidden'),screen!==0&&!!(flags&1)&&flags!==7);
}
console.log('PASS three native images, selector state and 24 visibility examples');
