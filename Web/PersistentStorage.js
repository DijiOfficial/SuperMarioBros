Module['preRun'] = [].concat(Module['preRun'] || []);
Module['preRun'].push(() =>
{
    FS.mkdir('/persist');
    FS.mount(IDBFS, {}, '/persist');

    addRunDependency('persist');
    FS.syncfs(true, (error) =>
    {
        if (error)
            console.error('Could not load saved files: ' + error);

        removeRunDependency('persist');
    });
});
