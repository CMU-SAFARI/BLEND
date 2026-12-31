all:blend

blend:
	@if [ ! -e bin ] ; then mkdir -p ./bin/ ; fi
	+$(MAKE) -C src
	cp ./src/blend ./bin/

test:
	+$(MAKE) -C src test

example:
	+$(MAKE) -C src example

clean:
	rm -rf bin/
	+$(MAKE) clean -C ./src/

.PHONY: all blend test example clean
