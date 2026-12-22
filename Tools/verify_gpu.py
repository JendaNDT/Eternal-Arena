"""Verify the runtime RHI and (optionally) D3D11 adapter, not just launch flags."""
import re


def selected(log, api=None, adapter=None):
    if api is not None:
        actual = set(re.findall(r'LogRHI: Using (?:Forced|Default) RHI: (\w+)', log))
        if actual != {'D3D' + api} or 'Chosen D3D'+api+' Adapter' not in log:
            raise ValueError(f'Expected D3D{api}, got {actual}')
    if adapter is not None:
        card = re.search(rf"LogD3D11RHI:\s+{adapter}\. '(.+?)' \(Feature Level", log)
        if api != '11' or not card or f'gpu="{card[1]}"' not in log:
            raise ValueError('Selected GPU differs from the requested adapter')
        print('Verified GPU', card[1])
        return card[1]
