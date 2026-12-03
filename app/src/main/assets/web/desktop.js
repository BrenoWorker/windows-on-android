(function () {
    if (window.__wdDesktop) return;
    window.__wdDesktop = 1;
    var MAJOR = '%MAJOR%', FULL = '%FULL%';
    function def(o, k, v) {
        try {
            Object.defineProperty(o, k, { get: function () { return v; }, configurable: true, enumerable: true });
        } catch (e) {}
    }
    var brands = [
        { brand: 'Google Chrome', version: MAJOR },
        { brand: 'Chromium', version: MAJOR },
        { brand: 'Not_A Brand', version: '24' }
    ];
    var fullList = [
        { brand: 'Google Chrome', version: FULL },
        { brand: 'Chromium', version: FULL },
        { brand: 'Not_A Brand', version: '24.0.0.0' }
    ];
    var high = {
        architecture: 'x86', bitness: '64', brands: brands, fullVersionList: fullList, mobile: false, model: '',
        platform: 'Windows', platformVersion: '15.0.0', uaFullVersion: FULL, wow64: false, formFactors: ['Desktop']
    };
    var uad = {
        brands: brands,
        mobile: false,
        platform: 'Windows',
        getHighEntropyValues: function (hints) {
            var r = { brands: brands, mobile: false, platform: 'Windows' };
            (hints || []).forEach(function (k) { if (k in high) r[k] = high[k]; });
            return Promise.resolve(r);
        },
        toJSON: function () { return { brands: brands, mobile: false, platform: 'Windows' }; }
    };
    try { if (window.NavigatorUAData) Object.setPrototypeOf(uad, NavigatorUAData.prototype); } catch (e) {}
    var N = Navigator.prototype;
    def(N, 'userAgentData', uad);
    def(N, 'platform', 'Win32');
    def(N, 'maxTouchPoints', 0);
    def(N, 'msMaxTouchPoints', 0);
    ['ontouchstart', 'ontouchend', 'ontouchmove', 'ontouchcancel', 'onorientationchange', 'orientation'].forEach(function (k) {
        [window, window.Window && Window.prototype, Document.prototype, HTMLElement.prototype, Element.prototype].forEach(function (o) {
            try { if (o) delete o[k]; } catch (e) {}
        });
    });
    try { if (window.TouchEvent) { window.__wdTouchEvent = window.TouchEvent; delete window.TouchEvent; } } catch (e) {}
    var S = Screen.prototype;
    def(S, 'width', 1920);
    def(S, 'height', 1080);
    def(S, 'availWidth', 1920);
    def(S, 'availHeight', 1032);
    try {
        var so = window.ScreenOrientation && ScreenOrientation.prototype;
        if (so) {
            def(so, 'type', 'landscape-primary');
            def(so, 'angle', 0);
        }
    } catch (e) {}
    var mm = window.matchMedia;
    if (mm) {
        var yes = '(min-width: 0px)', no = '(max-width: 0px)';
        window.matchMedia = function (q) {
            var s = String(q);
            var t = s
                .replace(/\(\s*(any-)?pointer\s*:\s*(fine|coarse|none)\s*\)/gi, function (m, a, v) { return v.toLowerCase() === 'fine' ? yes : no; })
                .replace(/\(\s*(any-)?hover\s*:\s*(hover|none)\s*\)/gi, function (m, a, v) { return v.toLowerCase() === 'hover' ? yes : no; })
                .replace(/\(\s*orientation\s*:\s*(portrait|landscape)\s*\)/gi, function (m, v) { return v.toLowerCase() === 'landscape' ? yes : no; });
            var r = mm.call(window, t);
            if (t !== s) {
                try { Object.defineProperty(r, 'media', { value: s }); } catch (e) {}
            }
            return r;
        };
    }
    function glFix(P) {
        if (!P || !P.getParameter) return;
        var g = P.getParameter;
        P.getParameter = function (p) {
            if (p === 37445) return 'Google Inc. (Intel)';
            if (p === 37446) return 'ANGLE (Intel, Intel(R) UHD Graphics 630 (0x00003E92) Direct3D11 vs_5_0 ps_5_0, D3D11)';
            return g.apply(this, arguments);
        };
    }
    glFix(window.WebGLRenderingContext && WebGLRenderingContext.prototype);
    glFix(window.WebGL2RenderingContext && WebGL2RenderingContext.prototype);
    var VP = 'width=1280';
    function fix(m) {
        if (m && m.tagName === 'META' && (m.getAttribute('name') || '').toLowerCase() === 'viewport' && m.getAttribute('content') !== VP) {
            m.setAttribute('content', VP);
        }
    }
    try {
        var metas = document.getElementsByTagName('meta');
        for (var i = 0; i < metas.length; i++) fix(metas[i]);
        new MutationObserver(function (list) {
            list.forEach(function (r) {
                if (r.type === 'attributes') fix(r.target);
                r.addedNodes && r.addedNodes.forEach(function (n) {
                    if (n.tagName === 'META') fix(n);
                    else if (n.getElementsByTagName) {
                        var inner = n.getElementsByTagName('meta');
                        for (var j = 0; j < inner.length; j++) fix(inner[j]);
                    }
                });
            });
        }).observe(document, { childList: true, subtree: true, attributes: true, attributeFilter: ['content', 'name'] });
    } catch (e) {}
})();
